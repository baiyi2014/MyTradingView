#include "BinanceAdapter.h"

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

QString BinanceAdapter::toBinanceInterval(const QString &interval)
{
    return interval.trimmed().toLower();
}

QString BinanceAdapter::streamName(const SeriesKey &key)
{
    return key.symbol.toLower() + QStringLiteral("@kline_") + toBinanceInterval(key.interval);
}

void BinanceAdapter::fetchHistory(const SeriesKey &key, int limit)
{
    QUrl url(kRestBase + QStringLiteral("/api/v3/klines"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("symbol"), key.symbol.toUpper());
    query.addQueryItem(QStringLiteral("interval"), toBinanceInterval(key.interval));
    query.addQueryItem(QStringLiteral("limit"), QString::number(limit));
    url.setQuery(query);

    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, key]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit historyFailed(key, reply->errorString());
            return;
        }

        const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
        if (!document.isArray()) {
            emit historyFailed(key, QStringLiteral("invalid response"));
            return;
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

        if (candles.isEmpty()) {
            emit historyFailed(key, QStringLiteral("empty klines"));
            return;
        }
        setOnline(true);
        emit historyReady(key, candles);
    });
}

void BinanceAdapter::subscribe(const SeriesKey &key)
{
    const QString stream = streamName(key);
    if (m_streams.contains(stream)) {
        return;
    }
    m_streams.insert(stream, key);
    rebuildSocket();
}

void BinanceAdapter::unsubscribe(const SeriesKey &key)
{
    bool changed = false;
    for (auto it = m_streams.begin(); it != m_streams.end();) {
        if (it.value() == key) {
            it = m_streams.erase(it);
            changed = true;
        } else {
            ++it;
        }
    }
    if (changed) {
        rebuildSocket();
    }
}

void BinanceAdapter::rebuildSocket()
{
    m_manualClose = true;
    m_socket.abort();

    if (m_streams.isEmpty()) {
        setOnline(false);
        return;
    }

    QStringList names = m_streams.keys();
    names.sort();
    const QUrl url(kWsBase + names.join(QLatin1Char('/')));
    m_socket.open(url);
}

void BinanceAdapter::scheduleReconnect()
{
    if (m_streams.isEmpty() || m_reconnectTimer.isActive()) {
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
    setOnline(true);
}

void BinanceAdapter::onDisconnected()
{
    if (m_manualClose) {
        m_manualClose = false;
        return;
    }
    setOnline(false);
    scheduleReconnect();
}

void BinanceAdapter::onSocketError()
{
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
