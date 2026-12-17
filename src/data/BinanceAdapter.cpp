#include "BinanceAdapter.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

namespace {

const QString kRestBase = QStringLiteral("https://data-api.binance.vision");
const QString kWsBase = QStringLiteral("wss://data-stream.binance.vision/stream?streams=");

double jsonNumber(const QJsonValue &value)
{
    return value.isString() ? value.toString().toDouble() : value.toDouble();
}

// Binance 周期代码：月线必须保留大写 M，其余一律小写（1D/1W -> 1d/1w）。
QString binanceInterval(const QString &interval)
{
    const QString trimmed = interval.trimmed();
    if (trimmed.endsWith(QLatin1Char('M'))) {
        return trimmed;
    }
    return trimmed.toLower();
}

QVector<Candle> parseKlines(const QByteArray &payload)
{
    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (!document.isArray()) {
        return {};
    }

    const QJsonArray rows = document.array();
    QVector<Candle> candles;
    candles.reserve(rows.size());
    for (const QJsonValue &rowValue : rows) {
        const QJsonArray row = rowValue.toArray();
        if (row.size() < 6) {
            continue;
        }
        Candle candle;
        candle.openTime = qint64(row.at(0).toDouble());
        candle.open = jsonNumber(row.at(1));
        candle.high = jsonNumber(row.at(2));
        candle.low = jsonNumber(row.at(3));
        candle.close = jsonNumber(row.at(4));
        candle.volume = jsonNumber(row.at(5));
        candles.append(candle);
    }
    return candles;
}

QUrl klinesUrl(const SeriesKey &key, int limit)
{
    QUrl url(kRestBase + QStringLiteral("/api/v3/klines"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("symbol"), key.symbol.toUpper());
    query.addQueryItem(QStringLiteral("interval"), binanceInterval(key.interval));
    query.addQueryItem(QStringLiteral("limit"), QString::number(limit));
    url.setQuery(query);
    return url;
}

} // namespace

BinanceAdapter::BinanceAdapter(QObject *parent)
    : IDataSource(parent)
{
    m_reconnectTimer.setSingleShot(true);
    connect(&m_reconnectTimer, &QTimer::timeout, this, [this]() {
        rebuildSocket();
    });

    connect(&m_socket, &QWebSocket::connected, this, &BinanceAdapter::onConnected);
    connect(&m_socket, &QWebSocket::disconnected, this, &BinanceAdapter::onDisconnected);
    connect(&m_socket, &QWebSocket::textMessageReceived,
            this, &BinanceAdapter::onTextMessage);
    connect(&m_socket, &QWebSocket::errorOccurred, this, &BinanceAdapter::onSocketError);
}

BinanceAdapter::~BinanceAdapter()
{
    m_manualClose = true;
    m_reconnectTimer.stop();
    disconnect(&m_socket, nullptr, this, nullptr);
    m_socket.abort();
}

QString BinanceAdapter::toBinanceInterval(const QString &interval)
{
    return binanceInterval(interval);
}

QString BinanceAdapter::streamName(const SeriesKey &key)
{
    return key.symbol.toLower() + QStringLiteral("@kline_") + toBinanceInterval(key.interval);
}

void BinanceAdapter::fetchHistory(const SeriesKey &key, int limit)
{
    QNetworkReply *reply = m_network.get(QNetworkRequest(klinesUrl(key, limit)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, key]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit historyFailed(key, reply->errorString());
            return;
        }

        const QVector<Candle> candles = parseKlines(reply->readAll());
        if (candles.isEmpty()) {
            emit historyFailed(key, QStringLiteral("empty klines"));
            return;
        }
        setOnline(true);
        emit historyReady(key, candles);
    });
}

void BinanceAdapter::fetchGap(const SeriesKey &key, qint64 fromOpenTime, int limit)
{
    QUrl url = klinesUrl(key, limit);
    QUrlQuery query(url);
    query.addQueryItem(QStringLiteral("startTime"), QString::number(fromOpenTime));
    url.setQuery(query);

    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, key]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            qWarning() << "BinanceAdapter: 缺口补拉失败" << key.symbol << key.interval
                       << reply->errorString();
            emit gapFailed(key);
            return;
        }

        const QVector<Candle> candles = parseKlines(reply->readAll());
        if (candles.isEmpty()) {
            emit gapFailed(key);
            return;
        }
        setOnline(true);
        emit gapReady(key, candles);
    });
}

void BinanceAdapter::checkSymbol(const QString &symbol)
{
    QUrl url(kRestBase + QStringLiteral("/api/v3/ticker/price"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("symbol"), symbol.trimmed().toUpper());
    url.setQuery(query);

    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, symbol]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        // 仅 HTTP 400 视为交易对不存在；网络异常时放行，避免误拒。
        const bool valid = status != 400;
        emit symbolChecked(symbol.trimmed().toUpper(), valid);
    });
}

void BinanceAdapter::subscribe(const SeriesKey &key)
{
    const QString stream = streamName(key);
    if (m_streams.contains(stream)) {
        return;
    }
    m_streams.insert(stream, key);
    if (m_connected) {
        sendStreamCommand(QStringLiteral("SUBSCRIBE"), { stream });
    } else {
        rebuildSocket();
    }
}

void BinanceAdapter::unsubscribe(const SeriesKey &key)
{
    QStringList removed;
    for (auto it = m_streams.begin(); it != m_streams.end();) {
        if (it.value() == key) {
            removed.append(it.key());
            it = m_streams.erase(it);
        } else {
            ++it;
        }
    }
    if (removed.isEmpty()) {
        return;
    }
    if (m_connected) {
        sendStreamCommand(QStringLiteral("UNSUBSCRIBE"), removed);
    } else {
        rebuildSocket();
    }
}

void BinanceAdapter::setTickerSymbols(const QStringList &symbols)
{
    QSet<QString> normalized;
    for (const QString &symbol : symbols) {
        const QString trimmed = symbol.trimmed().toUpper();
        if (!trimmed.isEmpty()) {
            normalized.insert(trimmed);
        }
    }
    if (normalized == m_tickerSymbols) {
        return;
    }

    const QSet<QString> added = normalized - m_tickerSymbols;
    const QSet<QString> removed = m_tickerSymbols - normalized;
    m_tickerSymbols = normalized;

    // 已连接时用 SUBSCRIBE/UNSUBSCRIBE 增量调整，避免重建连接导致全部标的短暂断流。
    if (!m_connected) {
        rebuildSocket();
        return;
    }

    QStringList removeStreams;
    for (const QString &symbol : removed) {
        removeStreams.append(symbol.toLower() + QStringLiteral("@miniTicker"));
    }
    QStringList addStreams;
    for (const QString &symbol : added) {
        addStreams.append(symbol.toLower() + QStringLiteral("@miniTicker"));
    }
    sendStreamCommand(QStringLiteral("UNSUBSCRIBE"), removeStreams);
    sendStreamCommand(QStringLiteral("SUBSCRIBE"), addStreams);
}

void BinanceAdapter::sendStreamCommand(const QString &method, const QStringList &streams)
{
    if (streams.isEmpty() || !m_connected) {
        return;
    }

    QJsonObject payload;
    payload.insert(QStringLiteral("method"), method);
    payload.insert(QStringLiteral("params"), QJsonArray::fromStringList(streams));
    payload.insert(QStringLiteral("id"), ++m_requestId);
    m_socket.sendTextMessage(QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)));
}

void BinanceAdapter::rebuildSocket()
{
    m_manualClose = true;
    m_socket.abort();
    m_connected = false;

    QStringList names = m_streams.keys();
    for (const QString &symbol : m_tickerSymbols) {
        names.append(symbol.toLower() + QStringLiteral("@miniTicker"));
    }

    if (names.isEmpty()) {
        setOnline(false);
        return;
    }

    names.sort();
    const QUrl url(kWsBase + names.join(QLatin1Char('/')));
    m_socket.open(url);
}

void BinanceAdapter::scheduleReconnect()
{
    if (m_streams.isEmpty() && m_tickerSymbols.isEmpty()) {
        return;
    }
    if (m_reconnectTimer.isActive()) {
        return;
    }
    m_reconnectTimer.start(m_reconnectDelay);
    m_reconnectDelay = qMin(m_reconnectDelay * 2, 15000);
}

void BinanceAdapter::setOnline(bool online)
{
    if (m_online == online) {
        return;
    }
    m_online = online;
    emit onlineChanged(online);
}

void BinanceAdapter::onConnected()
{
    m_reconnectDelay = 3000;
    m_connected = true;
    setOnline(true);
}

void BinanceAdapter::onDisconnected()
{
    m_connected = false;
    if (m_manualClose) {
        m_manualClose = false;
        return;
    }
    setOnline(false);
    scheduleReconnect();
}

void BinanceAdapter::onSocketError()
{
    m_connected = false;
    setOnline(false);
    scheduleReconnect();
}

void BinanceAdapter::onTextMessage(const QString &message)
{
    const QJsonDocument document = QJsonDocument::fromJson(message.toUtf8());
    if (!document.isObject()) {
        return;
    }

    const QJsonObject root = document.object();
    const QString stream = root.value(QStringLiteral("stream")).toString();
    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    if (stream.isEmpty() || data.isEmpty()) {
        return;
    }

    const auto streamIt = m_streams.constFind(stream);
    if (stream.endsWith(QStringLiteral("@miniTicker"), Qt::CaseInsensitive)) {
        if (data.value(QStringLiteral("e")).toString() != QStringLiteral("24hrMiniTicker")) {
            return;
        }
        const QString symbol = data.value(QStringLiteral("s")).toString().toUpper();
        if (!m_tickerSymbols.contains(symbol)) {
            return;
        }

        const double last = jsonNumber(data.value(QStringLiteral("c")));
        const double open = jsonNumber(data.value(QStringLiteral("o")));

        QVariantMap quote;
        quote.insert(QStringLiteral("symbol"), symbol);
        quote.insert(QStringLiteral("last"), last);
        quote.insert(QStringLiteral("changePercent"),
                     open > 0.0 ? (last - open) / open * 100.0 : 0.0);
        quote.insert(QStringLiteral("high"), jsonNumber(data.value(QStringLiteral("h"))));
        quote.insert(QStringLiteral("low"), jsonNumber(data.value(QStringLiteral("l"))));
        quote.insert(QStringLiteral("volume"), jsonNumber(data.value(QStringLiteral("v"))));
        quote.insert(QStringLiteral("quoteVolume"), jsonNumber(data.value(QStringLiteral("q"))));
        emit tickerUpdated(symbol, quote);
        return;
    }

    if (streamIt == m_streams.constEnd()) {
        return;
    }
    if (data.value(QStringLiteral("e")).toString() != QStringLiteral("kline")) {
        return;
    }

    const QJsonObject kline = data.value(QStringLiteral("k")).toObject();
    if (kline.isEmpty()) {
        return;
    }

    Candle candle;
    candle.openTime = qint64(kline.value(QStringLiteral("t")).toDouble());
    candle.open = jsonNumber(kline.value(QStringLiteral("o")));
    candle.high = jsonNumber(kline.value(QStringLiteral("h")));
    candle.low = jsonNumber(kline.value(QStringLiteral("l")));
    candle.close = jsonNumber(kline.value(QStringLiteral("c")));
    candle.volume = jsonNumber(kline.value(QStringLiteral("v")));

    emit candleUpdated(streamIt.value(), candle);
}
