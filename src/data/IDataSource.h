#pragma once

#include <QMetaType>
#include <QObject>
#include <QVector>

#include "core/Candle.h"
#include "core/SeriesKey.h"

Q_DECLARE_METATYPE(QVector<Candle>)

// 行情数据源抽象：历史 K 线拉取 + 实时订阅。
class IDataSource : public QObject
{
    Q_OBJECT

public:
    explicit IDataSource(QObject *parent = nullptr)
        : QObject(parent)
    {
    }
    ~IDataSource() override = default;

    virtual QString id() const = 0;
    virtual void fetchHistory(const SeriesKey &key, int limit) = 0;
    virtual void subscribe(const SeriesKey &key) = 0;
    virtual void unsubscribe(const SeriesKey &key) = 0;

signals:
    void historyReady(const SeriesKey &key, const QVector<Candle> &candles);
    void historyFailed(const SeriesKey &key, const QString &reason);
    void candleUpdated(const SeriesKey &key, const Candle &candle);
    void onlineChanged(bool online);
};
