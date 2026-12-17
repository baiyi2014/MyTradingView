#pragma once

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

#include "core/Candle.h"
#include "core/SeriesKey.h"

class BinanceAdapter;

// 行情中枢：管理序列订阅计数、历史加载与增量合并，向图表广播更新。
class MarketDataHub : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool online READ online NOTIFY onlineChanged)
    Q_PROPERTY(int barCount READ barCount NOTIFY barCountChanged)

public:
    explicit MarketDataHub(QObject *parent = nullptr);

    bool online() const { return m_online; }
    int barCount() const { return m_barCount; }

    void subscribe(const SeriesKey &key);
    void unsubscribe(const SeriesKey &key);
    QVector<Candle> candles(const SeriesKey &key) const;

    Q_INVOKABLE void setWatchSymbols(const QStringList &symbols);
    Q_INVOKABLE void setAlertSymbols(const QStringList &symbols);

    // 校验交易对是否存在，结果通过 symbolChecked 返回。
    Q_INVOKABLE void checkSymbol(const QString &symbol);

signals:
    void seriesChanged(const SeriesKey &key, bool reset);
    void seriesLoadFailed(const SeriesKey &key);
    void tickerUpdated(const QString &symbol, const QVariantMap &quote);
    void symbolChecked(const QString &symbol, bool valid);
    void onlineChanged();
    void barCountChanged();

private:
    struct SeriesState
    {
        SeriesKey key;
        QVector<Candle> candles;
        int refCount = 0;
        bool loading = false;
        bool gapLoading = false;
    };

    static QString cacheKey(const SeriesKey &key);

    void handleHistory(const SeriesKey &key, const QVector<Candle> &candles);
    void handleHistoryFailed(const SeriesKey &key);
    void handleCandle(const SeriesKey &key, const Candle &candle);
    void updateTickerSymbols();

    void refillGaps();
    void requestGap(const QString &cache);
    void handleGap(const SeriesKey &key, const QVector<Candle> &candles);
    void handleGapFailed(const SeriesKey &key);

    BinanceAdapter *m_binance = nullptr;
    QHash<QString, SeriesState> m_series;
    QStringList m_watchSymbols;
    QStringList m_alertSymbols;
    int m_barCount = 0;
    bool m_online = false;
    bool m_resyncNeeded = false;
};
