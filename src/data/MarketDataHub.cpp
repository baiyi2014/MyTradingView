#include "MarketDataHub.h"

#include "BinanceAdapter.h"

namespace {
// 单次补拉上限，与 Binance /api/v3/klines 的 limit 上限一致。
constexpr int kGapLimit = 1000;
constexpr int kHistoryLimit = 600;
} // namespace

MarketDataHub::MarketDataHub(QObject *parent)
    : QObject(parent)
    , m_binance(new BinanceAdapter(this))
{
    connect(m_binance, &IDataSource::historyReady, this, &MarketDataHub::handleHistory);
    connect(m_binance, &IDataSource::historyFailed, this,
            [this](const SeriesKey &key, const QString &) { handleHistoryFailed(key); });
    connect(m_binance, &IDataSource::candleUpdated, this, &MarketDataHub::handleCandle);
    connect(m_binance, &BinanceAdapter::gapReady, this, &MarketDataHub::handleGap);
    connect(m_binance, &BinanceAdapter::gapFailed, this, &MarketDataHub::handleGapFailed);
    connect(m_binance, &BinanceAdapter::symbolChecked, this, &MarketDataHub::symbolChecked);
    connect(m_binance, &BinanceAdapter::tickerUpdated, this, &MarketDataHub::tickerUpdated);
    connect(m_binance, &IDataSource::onlineChanged, this, [this](bool online) {
        if (m_online == online) {
            return;
        }
        m_online = online;
        if (!online) {
            // 断开期间 WebSocket 的 K 线不会到达，恢复后需要回补缺口。
            m_resyncNeeded = true;
        } else if (m_resyncNeeded) {
            m_resyncNeeded = false;
            refillGaps();
        }
        emit onlineChanged();
    });
}

QString MarketDataHub::cacheKey(const SeriesKey &key)
{
    return key.symbol.toUpper() + QLatin1Char('|') + key.interval;
}

void MarketDataHub::subscribe(const SeriesKey &key)
{
    if (key.symbol.isEmpty() || key.interval.isEmpty()) {
        return;
    }

    const QString cache = cacheKey(key);
    auto it = m_series.find(cache);
    if (it == m_series.end()) {
        it = m_series.insert(cache, SeriesState {});
    }
    it->key = key;

    it->refCount += 1;

    if (it->candles.isEmpty() && !it->loading) {
        it->loading = true;
        m_binance->fetchHistory(key, kHistoryLimit);
    }

    m_binance->subscribe(key);
}

void MarketDataHub::unsubscribe(const SeriesKey &key)
{
    const QString cache = cacheKey(key);
    auto it = m_series.find(cache);
    if (it == m_series.end()) {
        return;
    }
    if (it->refCount > 0) {
        it->refCount -= 1;
    }
    if (it->refCount == 0) {
        m_binance->unsubscribe(key);
    }
}

QVector<Candle> MarketDataHub::candles(const SeriesKey &key) const
{
    const auto it = m_series.constFind(cacheKey(key));
    return it == m_series.constEnd() ? QVector<Candle>() : it->candles;
}

void MarketDataHub::setWatchSymbols(const QStringList &symbols)
{
    m_watchSymbols = symbols;
    updateTickerSymbols();
}

void MarketDataHub::setAlertSymbols(const QStringList &symbols)
{
    m_alertSymbols = symbols;
    updateTickerSymbols();
}

void MarketDataHub::checkSymbol(const QString &symbol)
{
    m_binance->checkSymbol(symbol);
}

void MarketDataHub::updateTickerSymbols()
{
    QStringList symbols;
    const auto append = [&symbols](const QStringList &list) {
        for (const QString &symbol : list) {
            if (!symbols.contains(symbol, Qt::CaseInsensitive)) {
                symbols.append(symbol);
            }
        }
    };
    append(m_watchSymbols);
    append(m_alertSymbols);
    m_binance->setTickerSymbols(symbols);
}

void MarketDataHub::handleHistory(const SeriesKey &key, const QVector<Candle> &candles)
{
    SeriesState &state = m_series[cacheKey(key)];
    state.key = key;
    state.candles = candles;
    state.loading = false;
    state.gapLoading = false;
    m_barCount = candles.size();
    emit barCountChanged();
    emit seriesChanged(key, true);
}

void MarketDataHub::handleHistoryFailed(const SeriesKey &key)
{
    auto it = m_series.find(cacheKey(key));
    if (it != m_series.end()) {
        it->loading = false;
    }
    emit seriesLoadFailed(key);
}

void MarketDataHub::handleCandle(const SeriesKey &key, const Candle &candle)
{
    SeriesState &state = m_series[cacheKey(key)];
    state.key = key;
    QVector<Candle> &list = state.candles;

    if (list.isEmpty()) {
        list.append(candle);
    } else if (list.constLast().openTime == candle.openTime) {
        list.last() = candle;
    } else if (candle.openTime > list.constLast().openTime) {
        list.append(candle);
    } else {
        return;
    }

    m_barCount = list.size();
    emit barCountChanged();
    emit seriesChanged(key, false);
}

void MarketDataHub::refillGaps()
{
    for (auto it = m_series.begin(); it != m_series.end(); ++it) {
        if (it->refCount <= 0 || it->loading || it->gapLoading) {
            continue;
        }
        if (it->candles.isEmpty()) {
            // 断线期间历史请求失败的序列，重连后重新拉取首屏数据。
            it->loading = true;
            m_binance->fetchHistory(it->key, kHistoryLimit);
        } else {
            requestGap(it.key());
        }
    }
}

void MarketDataHub::requestGap(const QString &cache)
{
    auto it = m_series.find(cache);
    if (it == m_series.end() || it->candles.isEmpty() || it->gapLoading) {
        return;
    }
    it->gapLoading = true;
    m_binance->fetchGap(it->key, it->candles.constLast().openTime, kGapLimit);
}

void MarketDataHub::handleGap(const SeriesKey &key, const QVector<Candle> &candles)
{
    const QString cache = cacheKey(key);
    auto it = m_series.find(cache);
    if (it == m_series.end()) {
        return;
    }
    it->gapLoading = false;

    QVector<Candle> &list = it->candles;
    int added = 0;
    bool changed = false;
    for (const Candle &candle : candles) {
        if (list.isEmpty() || candle.openTime > list.constLast().openTime) {
            list.append(candle);
            ++added;
            changed = true;
        } else if (candle.openTime == list.constLast().openTime) {
            list.last() = candle;
            changed = true;
        }
    }

    if (changed) {
        m_barCount = list.size();
        emit barCountChanged();
        emit seriesChanged(key, false);
    }

    // 缺口超过单次上限时继续往后补拉。
    if (added > 0 && candles.size() >= kGapLimit) {
        requestGap(cache);
    }
}

void MarketDataHub::handleGapFailed(const SeriesKey &key)
{
    auto it = m_series.find(cacheKey(key));
    if (it != m_series.end()) {
        it->gapLoading = false;
    }
}
