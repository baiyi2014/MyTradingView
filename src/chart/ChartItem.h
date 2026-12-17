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

// 图表渲染项：SceneGraph 绘制 K 线，视口缩放/平移/十字光标，向 QML 提供坐标刻度。
class ChartItem : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString symbol READ symbol WRITE setSymbol NOTIFY symbolChanged)
    Q_PROPERTY(QString interval READ interval WRITE setInterval NOTIFY intervalChanged)
    Q_PROPERTY(QObject *marketData READ marketData WRITE setMarketData NOTIFY marketDataChanged)
    Q_PROPERTY(QVariantList overlays READ overlays WRITE setOverlays NOTIFY overlaysChanged)
    Q_PROPERTY(QVariantList overlayLegend READ overlayLegend NOTIFY overlayLegendChanged)
    Q_PROPERTY(qreal barSpacing READ barSpacing NOTIFY viewportChanged)
    Q_PROPERTY(double endIndex READ endIndex NOTIFY viewportChanged)
    Q_PROPERTY(QString activeTool READ activeTool WRITE setActiveTool NOTIFY activeToolChanged)
    Q_PROPERTY(QColor drawingColor READ drawingColor WRITE setDrawingColor NOTIFY drawingColorChanged)

    Q_PROPERTY(QColor upColor READ upColor WRITE setUpColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor downColor READ downColor WRITE setDownColor NOTIFY colorsChanged)
    Q_PROPERTY(qreal priceAxisWidth READ priceAxisWidth WRITE setPriceAxisWidth NOTIFY insetsChanged)
    Q_PROPERTY(qreal timeAxisHeight READ timeAxisHeight WRITE setTimeAxisHeight NOTIFY insetsChanged)

    Q_PROPERTY(qreal plotWidth READ plotWidth NOTIFY plotSizeChanged)
    Q_PROPERTY(qreal plotHeight READ plotHeight NOTIFY plotSizeChanged)
    Q_PROPERTY(QVariantList priceTicks READ priceTicks NOTIFY priceTicksChanged)
    Q_PROPERTY(QVariantList timeTicks READ timeTicks NOTIFY timeTicksChanged)

    Q_PROPERTY(bool crosshairVisible READ crosshairVisible NOTIFY crosshairChanged)
    Q_PROPERTY(qreal crosshairX READ crosshairX NOTIFY crosshairChanged)
    Q_PROPERTY(qreal crosshairY READ crosshairY NOTIFY crosshairChanged)
    Q_PROPERTY(QString crosshairPriceLabel READ crosshairPriceLabel NOTIFY crosshairChanged)
    Q_PROPERTY(bool linkedCrosshairVisible READ linkedCrosshairVisible NOTIFY crosshairChanged)
    Q_PROPERTY(qreal linkedCrosshairX READ linkedCrosshairX NOTIFY crosshairChanged)
    Q_PROPERTY(QVariantMap hoverInfo READ hoverInfo NOTIFY hoverInfoChanged)
    Q_PROPERTY(QVariantMap lastBarInfo READ lastBarInfo NOTIFY lastBarInfoChanged)

    Q_PROPERTY(int barCount READ barCount NOTIFY barCountChanged)
    Q_PROPERTY(QObject *link READ link WRITE setLink NOTIFY linkChanged)
    Q_PROPERTY(QString chartId READ chartId WRITE setChartId NOTIFY chartIdChanged)

public:
    explicit ChartItem(QQuickItem *parent = nullptr);

    QString symbol() const { return m_symbol; }
    void setSymbol(const QString &symbol);

    QString interval() const { return m_interval; }
    void setInterval(const QString &interval);

    QObject *marketData() const;
    void setMarketData(QObject *marketData);

    QVariantList overlays() const { return m_overlays; }
    void setOverlays(const QVariantList &overlays);

    QVariantList overlayLegend() const { return m_overlayLegend; }
    qreal barSpacing() const { return m_barSpacing; }
    double endIndex() const { return m_endIndex; }

    QString activeTool() const { return m_activeTool; }
    void setActiveTool(const QString &tool);

    QColor drawingColor() const { return m_drawingColor; }
    void setDrawingColor(const QColor &color);

    QColor upColor() const { return m_upColor; }
    void setUpColor(const QColor &color);

    QColor downColor() const { return m_downColor; }
    void setDownColor(const QColor &color);

    qreal priceAxisWidth() const { return m_priceAxisWidth; }
    void setPriceAxisWidth(qreal width);

    qreal timeAxisHeight() const { return m_timeAxisHeight; }
    void setTimeAxisHeight(qreal height);

    qreal plotWidth() const;
    qreal plotHeight() const;

    QVariantList priceTicks() const { return m_priceTicks; }
    QVariantList timeTicks() const { return m_timeTicks; }

    bool crosshairVisible() const { return m_crosshairVisible; }
    qreal crosshairX() const { return m_crosshairX; }
    qreal crosshairY() const { return m_crosshairY; }
    QString crosshairPriceLabel() const { return m_crosshairPriceLabel; }
    bool linkedCrosshairVisible() const { return m_linkedCrosshairVisible; }
    qreal linkedCrosshairX() const { return m_linkedCrosshairX; }
    QVariantMap hoverInfo() const { return m_hoverInfo; }
    QVariantMap lastBarInfo() const { return m_lastBarInfo; }
    int barCount() const { return int(m_candles.size()); }

    QObject *link() const { return m_link; }
    void setLink(QObject *link);

    QString chartId() const { return m_chartId; }
    void setChartId(const QString &chartId);

    Q_INVOKABLE void loadDemoData(const QString &symbol, const QString &interval, int barCount = 600);

signals:
    // 用户在该图上按下鼠标/滚动，用于多图时标记当前激活图。
    void paneActivated();
    void symbolChanged();
    void intervalChanged();
    void marketDataChanged();
    void overlaysChanged();
    void overlayLegendChanged();
    void viewportChanged();
    void activeToolChanged();
    void drawingColorChanged();
    void toolFinished();
    void colorsChanged();
    void insetsChanged();
    void plotSizeChanged();
    void priceTicksChanged();
    void timeTicksChanged();
    void crosshairChanged();
    void hoverInfoChanged();
    void lastBarInfoChanged();
    void barCountChanged();
    void linkChanged();
    void chartIdChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *data) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void applyLinkViewport();
    void applyLinkCrosshair();

private:
    struct DrawingPoint
    {
        double index = 0.0;
        double price = 0.0;
    };

    struct Drawing
    {
        QString type;
        DrawingPoint a;
        DrawingPoint b;
    };

    struct PersistedDrawing
    {
        QString type;
        qint64 time1 = 0;
        qint64 time2 = 0;
        double price1 = 0.0;
        double price2 = 0.0;
    };

    void updateTicks();
    void updateCrosshair(const QPointF &pos);
    void clearCrosshair();
    void resetView();
    void clampEndIndex();
    void notifyViewChanged();
    void resubscribe();
    void applySeriesReset(const QVector<Candle> &candles);
    void applySeriesUpdate();
    void recomputeOverlays();
    void updateOverlayLegend();

    void syncDrawingsWithData();
    void loadDrawings();
    void saveDrawings();
    void remapDrawings();
    void beginDrawAt(const QPointF &pos);
    void updatePendingDraw(const QPointF &pos);
    void finishDraw();
    int hitTest(const QPointF &pos) const;
    DrawingPoint dataPointAt(const QPointF &pos) const;
    QPointF screenPoint(const DrawingPoint &point) const;
    qint64 timeForIndex(double index) const;
    double indexForTime(qint64 time) const;

    double xForIndex(double index) const;
    double yForPrice(double price) const;
    double priceAtY(double y) const;

    QVariantMap candleMap(const Candle &candle, double price) const;
    QString formatPrice(double price) const;
    QString formatTime(qint64 ms) const;

    QVector<Candle> m_candles;
    QString m_symbol = QStringLiteral("BTCUSDT");
    QString m_interval = QStringLiteral("1h");

    MarketDataHub *m_hub = nullptr;
    SeriesKey m_subscribedKey;
    bool m_subscribed = false;

    double m_barSpacing = 9.0;
    double m_endIndex = 0.0;
    double m_viewMin = 0.0;
    double m_viewMax = 1.0;
    int m_priceDecimals = 2;

    QVariantList m_priceTicks;
    QVariantList m_timeTicks;

    QVariantList m_overlays;
    QVector<IndicatorLine> m_overlayLines;
    QVariantList m_overlayLegend;
    int m_hoverIndex = -1;

    QColor m_upColor = QColor(QStringLiteral("#26a69a"));
    QColor m_downColor = QColor(QStringLiteral("#ef5350"));
    qreal m_priceAxisWidth = 58.0;
    qreal m_timeAxisHeight = 22.0;

    bool m_crosshairVisible = false;
    qreal m_crosshairX = 0.0;
    qreal m_crosshairY = 0.0;
    QString m_crosshairPriceLabel;
    QVariantMap m_hoverInfo;
    QVariantMap m_lastBarInfo;

    bool m_dragging = false;
    qreal m_dragStartX = 0.0;
    double m_dragStartEndIndex = 0.0;
    QPointF m_lastHoverPos;
    bool m_hovering = false;

    QObject *m_link = nullptr;
    QString m_chartId;
    bool m_linkedCrosshairVisible = false;
    qreal m_linkedCrosshairX = 0.0;
    double m_crosshairPrice = 0.0;

    void publishViewport();
    void publishCrosshair();

    QString m_activeTool;
    QColor m_drawingColor = QColor(QStringLiteral("#2962ff"));
    QVector<Drawing> m_drawings;
    QVector<PersistedDrawing> m_persistedDrawings;
    QString m_drawingSymbol;
    int m_selectedDrawing = -1;
    bool m_drawingPending = false;
    Drawing m_pendingDrawing;
    bool m_draggingDrawing = false;
    Drawing m_dragOrigin;
    QPointF m_dragStartPos;
};
