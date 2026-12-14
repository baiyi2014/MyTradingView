#pragma once

#include <QColor>
#include <QPointF>
#include <QQuickItem>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QtQml/qqmlregistration.h>

#include "core/Candle.h"
#include "core/SeriesKey.h"
#include "indicators/IndicatorEngine.h"

class QSGNode;
class MarketDataHub;

// 副图指标项：绘制 VOL / MACD / RSI / KDJ，视口与主图同步。
class IndicatorItem : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString symbol READ symbol WRITE setSymbol NOTIFY symbolChanged)
    Q_PROPERTY(QString interval READ interval WRITE setInterval NOTIFY intervalChanged)
    Q_PROPERTY(QObject *marketData READ marketData WRITE setMarketData NOTIFY marketDataChanged)

    Q_PROPERTY(QString indicatorId READ indicatorId WRITE setIndicatorId NOTIFY indicatorChanged)
    Q_PROPERTY(QVariantMap params READ params WRITE setParams NOTIFY indicatorChanged)

    Q_PROPERTY(qreal barSpacing READ barSpacing WRITE setBarSpacing NOTIFY viewportChanged)
    Q_PROPERTY(double endIndex READ endIndex WRITE setEndIndex NOTIFY viewportChanged)

    Q_PROPERTY(qreal valueAxisWidth READ valueAxisWidth WRITE setValueAxisWidth NOTIFY insetsChanged)
    Q_PROPERTY(qreal timeAxisHeight READ timeAxisHeight WRITE setTimeAxisHeight NOTIFY insetsChanged)
    Q_PROPERTY(qreal plotWidth READ plotWidth NOTIFY plotSizeChanged)
    Q_PROPERTY(qreal plotHeight READ plotHeight NOTIFY plotSizeChanged)

    Q_PROPERTY(QColor upColor READ upColor WRITE setUpColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor downColor READ downColor WRITE setDownColor NOTIFY colorsChanged)

    Q_PROPERTY(QVariantList valueTicks READ valueTicks NOTIFY ticksChanged)
    Q_PROPERTY(QString title READ title NOTIFY infoChanged)
    Q_PROPERTY(QVariantList latestValues READ latestValues NOTIFY infoChanged)

public:
    explicit IndicatorItem(QQuickItem *parent = nullptr);

    QString symbol() const { return m_symbol; }
    void setSymbol(const QString &symbol);

    QString interval() const { return m_interval; }
    void setInterval(const QString &interval);

    QObject *marketData() const;
    void setMarketData(QObject *marketData);

    QString indicatorId() const { return m_indicatorId; }
    void setIndicatorId(const QString &id);

    QVariantMap params() const { return m_params; }
    void setParams(const QVariantMap &params);

    qreal barSpacing() const { return m_barSpacing; }
    void setBarSpacing(qreal spacing);

    double endIndex() const { return m_endIndex; }
    void setEndIndex(double index);

    qreal valueAxisWidth() const { return m_valueAxisWidth; }
    void setValueAxisWidth(qreal width);

    qreal timeAxisHeight() const { return m_timeAxisHeight; }
    void setTimeAxisHeight(qreal height);

    qreal plotWidth() const;
    qreal plotHeight() const;

    QColor upColor() const { return m_upColor; }
    void setUpColor(const QColor &color);

    QColor downColor() const { return m_downColor; }
    void setDownColor(const QColor &color);

    QVariantList valueTicks() const { return m_valueTicks; }
    QString title() const { return m_title; }
    QVariantList latestValues() const { return m_latestValues; }

signals:
    void symbolChanged();
    void intervalChanged();
    void marketDataChanged();
    void indicatorChanged();
    void viewportChanged();
    void insetsChanged();
    void plotSizeChanged();
    void colorsChanged();
    void ticksChanged();
    void infoChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *data) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void resubscribe();
    void recompute();
    void applySeries(const QVector<Candle> &candles);

    double xForIndex(double index) const;
    double yForValue(double value) const;

    QVector<Candle> m_candles;
    QString m_symbol = QStringLiteral("BTCUSDT");
    QString m_interval = QStringLiteral("1h");
    QString m_indicatorId;
    QVariantMap m_params;

    MarketDataHub *m_hub = nullptr;
    SeriesKey m_subscribedKey;
    bool m_subscribed = false;

    qreal m_barSpacing = 9.0;
    double m_endIndex = 0.0;
    double m_viewMin = 0.0;
    double m_viewMax = 1.0;
    int m_valueDecimals = 2;

    qreal m_valueAxisWidth = 58.0;
    qreal m_timeAxisHeight = 22.0;
    QColor m_upColor = QColor(QStringLiteral("#26a69a"));
    QColor m_downColor = QColor(QStringLiteral("#ef5350"));

    IndicatorResult m_result;
    QVariantList m_valueTicks;
    QVariantList m_latestValues;
    QString m_title;
};
