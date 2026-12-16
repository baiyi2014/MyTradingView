#include "MarketDataHub.h"

#include "BinanceAdapter.h"

MarketDataHub::MarketDataHub(QObject *parent)
    : QObject(parent)
    , m_binance(new BinanceAdapter(this))
{
    connect(m_binance, &IDataSource::historyReady, this, &MarketDataHub::handleHistory);
    connect(m_binance, &IDataSource::historyFailed, this,
            [this](const SeriesKey &key, const QString &) { handleHistoryFailed(key); });
    connect(m_binance, &IDataSource::candleUpdated, this, &MarketDataHub::handleCandle);
    connect(m_binance, &BinanceAdapter::tickerUpdated, this, &MarketDataHub::tickerUpdated);
    connect(m_binance, &IDataSource::onlineChanged, this, [this](bool online) {
        if (m_online == online) {
            return;
        }
        m_online = online;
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

    it->refCount += 1;

    if (it->candles.isEmpty() && !it->loading) {
        it->loading = true;
        m_binance->fetchHistory(key, 600);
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
    state.candles = candles;
    state.loading = false;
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
