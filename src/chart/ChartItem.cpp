#include "ChartItem.h"

#include <QCursor>
#include <QDateTime>
#include <QHoverEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSettings>
#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGNode>
#include <QWheelEvent>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <limits>

#include "core/SampleSeries.h"
#include "data/MarketDataHub.h"
#include "ChartLink.h"

namespace {

double niceStep(double raw)
{
    if (!(raw > 0.0)) {
        return 1.0;
    }
    const double exponent = std::floor(std::log10(raw));
    const double base = std::pow(10.0, exponent);
    const double fraction = raw / base;

    double nice = 10.0;
    if (fraction <= 1.0) {
        nice = 1.0;
    } else if (fraction <= 2.0) {
        nice = 2.0;
    } else if (fraction <= 2.5) {
        nice = 2.5;
    } else if (fraction <= 5.0) {
        nice = 5.0;
    }
    return nice * base;
}

int decimalsForStep(double step)
{
    step = qMax(step, 1e-9);
    return qBound(0, int(std::ceil(-std::log10(step))), 8);
}

void appendRect(QVector<QPointF> &out, double x, double y, double width, double height)
{
    if (!(width > 0.0) || !(height > 0.0)) {
        return;
    }
    out.append(QPointF(x, y));
    out.append(QPointF(x + width, y));
    out.append(QPointF(x, y + height));
    out.append(QPointF(x + width, y));
    out.append(QPointF(x + width, y + height));
    out.append(QPointF(x, y + height));
}

void syncGeometryNode(QSGGeometryNode *node, const QVector<QPointF> &vertices, const QColor &color,
                      QSGGeometry::DrawingMode mode = QSGGeometry::DrawTriangles)
{
    auto *material = static_cast<QSGFlatColorMaterial *>(node->material());
    if (!material) {
        material = new QSGFlatColorMaterial;
        node->setMaterial(material);
        node->setFlag(QSGNode::OwnsMaterial, true);
    }
    material->setColor(color);

    auto *geometry = node->geometry();
    if (!geometry) {
        geometry = new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 0);
        node->setGeometry(geometry);
        node->setFlag(QSGNode::OwnsGeometry, true);
    }
    geometry->setDrawingMode(mode);

    geometry->allocate(vertices.size());
    auto *vertexData = geometry->vertexDataAsPoint2D();
    for (int i = 0; i < vertices.size(); ++i) {
        vertexData[i].set(float(vertices.at(i).x()), float(vertices.at(i).y()));
    }

    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
}

} // namespace

ChartItem::ChartItem(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setCursor(QCursor(Qt::CrossCursor));
}

void ChartItem::setUpColor(const QColor &color)
{
    if (m_upColor == color) {
        return;
    }
    m_upColor = color;
    emit colorsChanged();
    update();
}

void ChartItem::setDownColor(const QColor &color)
{
    if (m_downColor == color) {
        return;
    }
    m_downColor = color;
    emit colorsChanged();
    update();
}

void ChartItem::setPriceAxisWidth(qreal width)
{
    if (qFuzzyCompare(m_priceAxisWidth, width)) {
        return;
    }
    m_priceAxisWidth = width;
    emit insetsChanged();
    emit plotSizeChanged();
    updateTicks();
    update();
}

void ChartItem::setTimeAxisHeight(qreal height)
{
    if (qFuzzyCompare(m_timeAxisHeight, height)) {
        return;
    }
    m_timeAxisHeight = height;
    emit insetsChanged();
    emit plotSizeChanged();
    updateTicks();
    update();
}

qreal ChartItem::plotWidth() const
{
    return qMax<qreal>(0.0, width() - m_priceAxisWidth);
}

qreal ChartItem::plotHeight() const
{
    return qMax<qreal>(0.0, height() - m_timeAxisHeight);
}

void ChartItem::setSymbol(const QString &symbol)
{
    const QString normalized = symbol.trimmed().toUpper();
    if (normalized == m_symbol) {
        return;
    }
    m_symbol = normalized;
    m_drawingSymbol.clear();
    m_persistedDrawings.clear();
    m_drawings.clear();
    m_selectedDrawing = -1;
    if (auto *chartLink = qobject_cast<ChartLink *>(m_link)) {
        chartLink->resetViewport();
    }
    emit symbolChanged();
    resubscribe();
}

void ChartItem::setInterval(const QString &interval)
{
    if (interval == m_interval) {
        return;
    }
    m_interval = interval;
    if (auto *chartLink = qobject_cast<ChartLink *>(m_link)) {
        chartLink->resetViewport();
    }
    emit intervalChanged();
    resubscribe();
}

QObject *ChartItem::marketData() const
{
    return m_hub;
}

void ChartItem::setMarketData(QObject *marketData)
{
    auto *hub = qobject_cast<MarketDataHub *>(marketData);
    if (hub == m_hub) {
        return;
    }

    if (m_hub) {
        disconnect(m_hub, nullptr, this, nullptr);
        if (m_subscribed) {
            m_hub->unsubscribe(m_subscribedKey);
            m_subscribed = false;
        }
    }

    m_hub = hub;

    if (m_hub) {
        connect(m_hub, &MarketDataHub::seriesChanged, this,
                [this](const SeriesKey &key, bool reset) {
                    if (!m_hub || !m_subscribed || key != m_subscribedKey) {
                        return;
                    }
                    if (reset) {
                        applySeriesReset(m_hub->candles(key));
                    } else {
                        applySeriesUpdate();
                    }
                });
        connect(m_hub, &MarketDataHub::seriesLoadFailed, this,
                [this](const SeriesKey &key) {
                    if (!m_subscribed || key != m_subscribedKey) {
                        return;
                    }
                    if (m_candles.isEmpty()) {
                        loadDemoData(m_symbol, m_interval);
                    }
                });
    }

    emit marketDataChanged();
    resubscribe();
}

void ChartItem::resubscribe()
{
    if (!m_hub || m_symbol.isEmpty() || m_interval.isEmpty()) {
        return;
    }

    const SeriesKey key { m_symbol, m_interval };
    if (m_subscribed && key == m_subscribedKey) {
        return;
    }
    if (m_subscribed) {
        m_hub->unsubscribe(m_subscribedKey);
    }

    m_subscribedKey = key;
    m_subscribed = true;
    m_hub->subscribe(key);

    const QVector<Candle> cached = m_hub->candles(key);
    if (!cached.isEmpty()) {
        applySeriesReset(cached);
    } else {
        // 历史尚未返回时先用示例数据占位，避免空图。
        loadDemoData(m_symbol, m_interval);
    }
}

void ChartItem::applySeriesReset(const QVector<Candle> &candles)
{
    if (candles.isEmpty()) {
        return;
    }

    m_candles = candles;
    m_barSpacing = 9.0;
    m_endIndex = double(m_candles.size()) + 2.0;
    clampEndIndex();

    syncDrawingsWithData();

    applyLinkViewport();

    m_lastBarInfo = candleMap(m_candles.constLast(), m_candles.constLast().close);

    recomputeOverlays();
    emit barCountChanged();
    emit lastBarInfoChanged();
    notifyViewChanged();
}

void ChartItem::applySeriesUpdate()
{
    if (!m_hub || !m_subscribed) {
        return;
    }

    const QVector<Candle> candles = m_hub->candles(m_subscribedKey);
    if (candles.isEmpty()) {
        return;
    }

    const int oldSize = int(m_candles.size());
    const double rightMargin = m_endIndex - double(oldSize);
    m_candles = candles;

    if (oldSize == 0) {
        m_endIndex = double(m_candles.size()) + 2.0;
    } else if (rightMargin < 3.0) {
        // 视图停留在最新处时跟随新 K 线右移。
        m_endIndex += double(m_candles.size() - oldSize);
    }
    clampEndIndex();

    m_lastBarInfo = candleMap(m_candles.constLast(), m_candles.constLast().close);

    recomputeOverlays();
    emit barCountChanged();
    emit lastBarInfoChanged();
    notifyViewChanged();
}

void ChartItem::setOverlays(const QVariantList &overlays)
{
    m_overlays = overlays;
    emit overlaysChanged();
    recomputeOverlays();
    update();
}

void ChartItem::recomputeOverlays()
{
    m_overlayLines.clear();
    for (const QVariant &item : m_overlays) {
        const QVariantMap spec = item.toMap();
        const QString id = spec.value(QStringLiteral("id")).toString();
        if (id.isEmpty()) {
            continue;
        }
        const QVariantMap params = spec.value(QStringLiteral("params")).toMap();
        const IndicatorResult result = IndicatorEngine::compute(id, params, m_candles);
        for (const IndicatorLine &line : result.lines) {
            if (!line.histogram) {
                m_overlayLines.append(line);
            }
        }
    }
    updateOverlayLegend();
}

void ChartItem::updateOverlayLegend()
{
    QVariantList legend;
    if (!m_candles.isEmpty() && !m_overlayLines.isEmpty()) {
        int index = m_crosshairVisible ? m_hoverIndex : int(m_candles.size()) - 1;
        index = qBound(0, index, int(m_candles.size()) - 1);

        for (const IndicatorLine &line : m_overlayLines) {
            if (index >= line.values.size()) {
                continue;
            }
            const double value = line.values.at(index);
            if (!std::isfinite(value)) {
                continue;
            }
            QVariantMap entry;
            entry.insert(QStringLiteral("name"), line.name);
            entry.insert(QStringLiteral("color"), line.color);
            entry.insert(QStringLiteral("value"), QString::number(value, 'f', m_priceDecimals));
            legend.append(entry);
        }
    }

    if (legend == m_overlayLegend) {
        return;
    }
    m_overlayLegend = legend;
    emit overlayLegendChanged();
}

void ChartItem::loadDemoData(const QString &symbol, const QString &interval, int barCount)
{
    m_symbol = symbol;
    m_interval = interval;
    m_candles = SampleData::generate(symbol, interval, barCount);

    m_barSpacing = 9.0;
    m_endIndex = double(m_candles.size()) + 2.0;
    clampEndIndex();

    m_lastBarInfo = m_candles.isEmpty() ? QVariantMap()
                                        : candleMap(m_candles.constLast(), m_candles.constLast().close);

    syncDrawingsWithData();
    recomputeOverlays();
    emit barCountChanged();
    emit lastBarInfoChanged();
    notifyViewChanged();
}

void ChartItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);

    emit plotSizeChanged();
    updateTicks();
    if (m_hovering) {
        updateCrosshair(m_lastHoverPos);
    }
    update();
}

QSGNode *ChartItem::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    QSGNode *root = oldNode;
    if (!root) {
        root = new QSGNode;
    }
    while (QSGNode *child = root->firstChild()) {
        root->removeChildNode(child);
        delete child;
    }

    QVector<QPointF> upVertices;
    QVector<QPointF> downVertices;

    const double pw = plotWidth();
    const double ph = plotHeight();

    if (!m_candles.isEmpty() && pw > 1.0 && ph > 1.0) {
        const double firstD = m_endIndex - pw / m_barSpacing;
        const int first = qMax(0, int(std::floor(firstD)) - 1);
        const int last = qMin(int(m_candles.size()) - 1, int(std::ceil(m_endIndex)) + 1);

        const double bodyWidth = qMax(1.0, m_barSpacing * 0.66);
        const double wickWidth = qMax(1.0, m_barSpacing * 0.14);

        for (int i = first; i <= last; ++i) {
            const Candle &candle = m_candles.at(i);
            const double x = xForIndex(i);
            if (x < -bodyWidth || x > pw + bodyWidth) {
                continue;
            }

            QVector<QPointF> &target = (candle.close >= candle.open) ? upVertices : downVertices;

            const double yHigh = yForPrice(candle.high);
            const double yLow = yForPrice(candle.low);
            const double yOpen = yForPrice(candle.open);
            const double yClose = yForPrice(candle.close);
            const double bodyTop = qMin(yOpen, yClose);
            const double bodyHeight = qMax(1.0, qAbs(yClose - yOpen));

            appendRect(target, x - wickWidth / 2.0, yHigh, wickWidth, qMax(1.0, yLow - yHigh));
            appendRect(target, x - bodyWidth / 2.0, bodyTop, bodyWidth, bodyHeight);
        }
    }

    auto *upNode = new QSGGeometryNode;
    syncGeometryNode(upNode, upVertices, m_upColor);
    root->appendChildNode(upNode);

    auto *downNode = new QSGGeometryNode;
    syncGeometryNode(downNode, downVertices, m_downColor);
    root->appendChildNode(downNode);

    for (const IndicatorLine &line : m_overlayLines) {
        QVector<QPointF> vertices;
        const int count = qMin(line.values.size(), m_candles.size());
        for (int i = 0; i < count; ++i) {
            const double value = line.values.at(i);
            if (!std::isfinite(value)) {
                continue;
            }
            vertices.append(QPointF(xForIndex(i), yForPrice(value)));
        }
        if (vertices.size() < 2) {
            continue;
        }
        auto *lineNode = new QSGGeometryNode;
        syncGeometryNode(lineNode, vertices, line.color, QSGGeometry::DrawLineStrip);
        root->appendChildNode(lineNode);
    }

    const auto addPolyline = [&](const QVector<QPointF> &points, const QColor &color, bool closed) {
        QVector<QPointF> vertices = points;
        if (closed && vertices.size() >= 3) {
            vertices.append(vertices.first());
        }
        if (vertices.size() < 2) {
            return;
        }
        auto *node = new QSGGeometryNode;
        syncGeometryNode(node, vertices, color, QSGGeometry::DrawLineStrip);
        root->appendChildNode(node);
    };

    const auto addFill = [&](const QVector<QPointF> &triangles, const QColor &color) {
        if (triangles.isEmpty()) {
            return;
        }
        auto *node = new QSGGeometryNode;
        syncGeometryNode(node, triangles, color, QSGGeometry::DrawTriangles);
        root->appendChildNode(node);
    };

    const auto renderDrawing = [&](const Drawing &drawing, bool selected, bool preview) {
        if (preview && drawing.b.index == drawing.a.index && drawing.b.price == drawing.a.price) {
            return;
        }
        QColor color = m_drawingColor;
        if (preview) {
            color.setAlpha(160);
        } else if (selected) {
            color = color.lighter(130);
        }

        const QPointF a = screenPoint(drawing.a);
        const QPointF b = screenPoint(drawing.b);

        if (drawing.type == QLatin1String("hline")) {
            const double y = yForPrice(drawing.a.price);
            addPolyline({ QPointF(0.0, y), QPointF(pw, y) }, color, false);
            return;
        }

        if (drawing.type == QLatin1String("trendline")) {
            addPolyline({ a, b }, color, false);
        } else if (drawing.type == QLatin1String("rectangle")) {
            const double left = qMin(a.x(), b.x());
            const double right = qMax(a.x(), b.x());
            const double top = qMin(a.y(), b.y());
            const double bottom = qMax(a.y(), b.y());

            QColor fill = color;
            fill.setAlpha(preview ? 26 : 38);
            QVector<QPointF> triangles;
            appendRect(triangles, left, top, right - left, bottom - top);
            addFill(triangles, fill);
            addPolyline({ QPointF(left, top), QPointF(right, top), QPointF(right, bottom),
                          QPointF(left, bottom) },
                        color, true);
        } else if (drawing.type == QLatin1String("fib")) {
            static const double ratios[] = { 0.0, 0.236, 0.382, 0.5, 0.618, 0.786, 1.0 };
            const double left = qMin(a.x(), b.x());
            const double right = qMax(a.x(), b.x());
            for (double ratio : ratios) {
                const double price = drawing.a.price + (drawing.b.price - drawing.a.price) * ratio;
                const double y = yForPrice(price);
                addPolyline({ QPointF(left, y), QPointF(right, y) }, color, false);
            }
        }

        if (selected && !preview) {
            const QColor handleColor(QStringLiteral("#ffffff"));
            const double size = 4.0;
            QVector<QPointF> firstHandle;
            QVector<QPointF> secondHandle;
            appendRect(firstHandle, a.x() - size / 2.0, a.y() - size / 2.0, size, size);
            appendRect(secondHandle, b.x() - size / 2.0, b.y() - size / 2.0, size, size);
            addFill(firstHandle, handleColor);
            addFill(secondHandle, handleColor);
        }
    };

    for (int i = 0; i < m_drawings.size(); ++i) {
        renderDrawing(m_drawings.at(i), i == m_selectedDrawing, false);
    }
    if (m_drawingPending) {
        renderDrawing(m_pendingDrawing, false, true);
    }

    return root;
}

void ChartItem::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }

    forceActiveFocus();
    emit paneActivated();

    if (!m_activeTool.isEmpty() && m_activeTool != QLatin1String("cursor")) {
        beginDrawAt(event->position());
        event->accept();
        return;
    }

    const int hit = hitTest(event->position());
    if (hit >= 0) {
        m_selectedDrawing = hit;
        m_draggingDrawing = true;
        m_dragOrigin = m_drawings.at(hit);
        m_dragStartPos = event->position();
        update();
        event->accept();
        return;
    }
    m_selectedDrawing = -1;

    m_dragging = true;
    m_dragStartX = event->position().x();
    m_dragStartEndIndex = m_endIndex;
    update();
    event->accept();
}

void ChartItem::mouseMoveEvent(QMouseEvent *event)
{
    if (m_drawingPending) {
        updatePendingDraw(event->position());
        event->accept();
        return;
    }

    if (m_draggingDrawing && m_selectedDrawing >= 0 && m_selectedDrawing < m_drawings.size()) {
        const DrawingPoint start = dataPointAt(m_dragStartPos);
        const DrawingPoint now = dataPointAt(event->position());
        Drawing &drawing = m_drawings[m_selectedDrawing];
        drawing.a.index = m_dragOrigin.a.index + (now.index - start.index);
        drawing.b.index = m_dragOrigin.b.index + (now.index - start.index);
        drawing.a.price = m_dragOrigin.a.price + (now.price - start.price);
        drawing.b.price = m_dragOrigin.b.price + (now.price - start.price);
        update();
        event->accept();
        return;
    }

    if (m_dragging) {
        const double deltaX = event->position().x() - m_dragStartX;
        m_endIndex = m_dragStartEndIndex - deltaX / m_barSpacing;
        clampEndIndex();
        if (m_hovering) {
            updateCrosshair(event->position());
        }
        updateTicks();
        emit viewportChanged();
        publishViewport();
        update();
    } else {
        updateCrosshair(event->position());
    }
    event->accept();
}

void ChartItem::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }

    if (m_drawingPending) {
        finishDraw();
        event->accept();
        return;
    }

    if (m_draggingDrawing) {
        m_draggingDrawing = false;
        saveDrawings();
        event->accept();
        return;
    }

    m_dragging = false;
    event->accept();
}

void ChartItem::mouseDoubleClickEvent(QMouseEvent *event)
{
    resetView();
    event->accept();
}

void ChartItem::wheelEvent(QWheelEvent *event)
{
    const double step = event->angleDelta().y();
    if (qFuzzyIsNull(step)) {
        event->ignore();
        return;
    }

    const double pw = plotWidth();
    const double x = qBound(0.0, event->position().x(), pw);
    const double anchorIndex = m_endIndex - (pw - x) / m_barSpacing;

    const double factor = std::pow(1.0018, step);
    m_barSpacing = qBound(2.0, m_barSpacing * factor, 80.0);
    m_endIndex = anchorIndex + (pw - x) / m_barSpacing;
    clampEndIndex();
    emit paneActivated();

    if (m_hovering) {
        updateCrosshair(event->position());
    }
    updateTicks();
    emit viewportChanged();
    publishViewport();
    update();
    event->accept();
}

void ChartItem::hoverMoveEvent(QHoverEvent *event)
{
    m_hovering = true;
    m_lastHoverPos = event->position();
    updateCrosshair(m_lastHoverPos);
    QQuickItem::hoverMoveEvent(event);
}

void ChartItem::hoverLeaveEvent(QHoverEvent *event)
{
    m_hovering = false;
    clearCrosshair();
    QQuickItem::hoverLeaveEvent(event);
}

void ChartItem::updateTicks()
{
    m_priceTicks.clear();
    m_timeTicks.clear();

    const double pw = plotWidth();
    const double ph = plotHeight();

    if (m_candles.isEmpty() || pw <= 1.0 || ph <= 1.0) {
        m_viewMin = 0.0;
        m_viewMax = 1.0;
        emit priceTicksChanged();
        emit timeTicksChanged();
        return;
    }

    const double firstD = m_endIndex - pw / m_barSpacing;
    const int first = qMax(0, int(std::floor(firstD)) - 1);
    const int last = qMin(int(m_candles.size()) - 1, int(std::ceil(m_endIndex)) + 1);

    if (last < first) {
        emit priceTicksChanged();
        emit timeTicksChanged();
        return;
    }

    double low = std::numeric_limits<double>::max();
    double high = std::numeric_limits<double>::lowest();
    for (int i = first; i <= last; ++i) {
        low = qMin(low, m_candles.at(i).low);
        high = qMax(high, m_candles.at(i).high);
    }
    if (!(high > low)) {
        low -= 1.0;
        high += 1.0;
    }

    const double padding = (high - low) * 0.08;
    m_viewMin = low - padding;
    m_viewMax = high + padding;

    const double step = niceStep((m_viewMax - m_viewMin) / 6.0);
    m_priceDecimals = decimalsForStep(step);

    for (double price = std::ceil(m_viewMin / step) * step;
         price <= m_viewMax + step * 1e-6; price += step) {
        QVariantMap tick;
        tick.insert(QStringLiteral("price"), price);
        tick.insert(QStringLiteral("label"), formatPrice(price));
        tick.insert(QStringLiteral("y"), yForPrice(price));
        m_priceTicks.append(tick);
    }

    int barStep = 1;
    while (barStep * m_barSpacing < 90.0) {
        barStep *= 2;
    }
    for (int index = ((first + barStep - 1) / barStep) * barStep; index <= last; index += barStep) {
        const double x = xForIndex(index);
        if (x < 8.0 || x > pw - 8.0) {
            continue;
        }
        QVariantMap tick;
        tick.insert(QStringLiteral("x"), x);
        tick.insert(QStringLiteral("label"), formatTime(m_candles.at(index).openTime));
        m_timeTicks.append(tick);
    }

    emit priceTicksChanged();
    emit timeTicksChanged();
    updateOverlayLegend();
}

void ChartItem::updateCrosshair(const QPointF &pos)
{
    const double pw = plotWidth();
    const double ph = plotHeight();

    if (m_candles.isEmpty() || pos.x() < 0.0 || pos.y() < 0.0 || pos.x() > pw || pos.y() > ph) {
        clearCrosshair();
        return;
    }

    int index = int(std::llround(m_endIndex - (pw - pos.x()) / m_barSpacing));
    index = qBound(0, index, int(m_candles.size()) - 1);

    const double price = priceAtY(pos.y());
    m_crosshairX = xForIndex(index);
    m_crosshairY = pos.y();
    m_crosshairPrice = price;
    m_crosshairPriceLabel = formatPrice(price);
    m_hoverIndex = index;
    m_hoverInfo = candleMap(m_candles.at(index), price);
    m_crosshairVisible = true;

    updateOverlayLegend();
    emit crosshairChanged();
    emit hoverInfoChanged();
    publishCrosshair();
    update();
}

void ChartItem::clearCrosshair()
{
    if (!m_crosshairVisible) {
        return;
    }
    m_crosshairVisible = false;
    m_hoverIndex = -1;
    m_hoverInfo.clear();
    updateOverlayLegend();
    emit crosshairChanged();
    emit hoverInfoChanged();
    publishCrosshair();
    update();
}

void ChartItem::resetView()
{
    m_barSpacing = 9.0;
    m_endIndex = double(m_candles.size()) + 2.0;
    clampEndIndex();
    if (m_hovering) {
        updateCrosshair(m_lastHoverPos);
    }
    notifyViewChanged();
    publishViewport();
}

void ChartItem::clampEndIndex()
{
    const double barsVisible = plotWidth() > 1.0 ? plotWidth() / m_barSpacing : 120.0;
    const double minEnd = barsVisible;
    const double maxEnd = qMax(minEnd, double(m_candles.size()) + barsVisible * 0.8);
    m_endIndex = qBound(minEnd, m_endIndex, maxEnd);
}

void ChartItem::notifyViewChanged()
{
    emit viewportChanged();
    updateTicks();
    update();
}

double ChartItem::xForIndex(double index) const
{
    return plotWidth() - (m_endIndex - index) * m_barSpacing;
}

double ChartItem::yForPrice(double price) const
{
    const double range = m_viewMax - m_viewMin;
    if (range <= 0.0) {
        return plotHeight() / 2.0;
    }
    return plotHeight() * (1.0 - (price - m_viewMin) / range);
}

double ChartItem::priceAtY(double y) const
{
    const double ph = plotHeight();
    if (ph <= 0.0) {
        return m_viewMin;
    }
    return m_viewMin + (1.0 - y / ph) * (m_viewMax - m_viewMin);
}

QVariantMap ChartItem::candleMap(const Candle &candle, double price) const
{
    QVariantMap map;
    map.insert(QStringLiteral("time"), candle.openTime);
    map.insert(QStringLiteral("open"), candle.open);
    map.insert(QStringLiteral("high"), candle.high);
    map.insert(QStringLiteral("low"), candle.low);
    map.insert(QStringLiteral("close"), candle.close);
    map.insert(QStringLiteral("volume"), candle.volume);
    map.insert(QStringLiteral("price"), price);
    map.insert(QStringLiteral("priceLabel"), formatPrice(price));
    return map;
}

QString ChartItem::formatPrice(double price) const
{
    return QString::number(price, 'f', m_priceDecimals);
}

QString ChartItem::formatTime(qint64 ms) const
{
    const QString interval = m_interval.trimmed();
    // 月线用大写 M，需与分钟（小写 m）区分开。
    QString format = QStringLiteral("HH:mm");
    if (interval.endsWith(QLatin1Char('M'))) {
        format = QStringLiteral("yyyy-MM");
    } else if (interval.endsWith(QLatin1Char('d'), Qt::CaseInsensitive)
               || interval.endsWith(QLatin1Char('w'), Qt::CaseInsensitive)) {
        format = QStringLiteral("MM-dd");
    }
    return QDateTime::fromMSecsSinceEpoch(ms).toString(format);
}

void ChartItem::setActiveTool(const QString &tool)
{
    if (tool == m_activeTool) {
        return;
    }
    m_activeTool = tool;
    m_drawingPending = false;
    emit activeToolChanged();
    update();
}

void ChartItem::setDrawingColor(const QColor &color)
{
    if (m_drawingColor == color) {
        return;
    }
    m_drawingColor = color;
    emit drawingColorChanged();
    update();
}

void ChartItem::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Delete && m_selectedDrawing >= 0
        && m_selectedDrawing < m_drawings.size()) {
        m_drawings.removeAt(m_selectedDrawing);
        m_selectedDrawing = -1;
        saveDrawings();
        update();
        event->accept();
        return;
    }
    QQuickItem::keyPressEvent(event);
}

ChartItem::DrawingPoint ChartItem::dataPointAt(const QPointF &pos) const
{
    DrawingPoint point;
    const double pw = plotWidth();
    if (pw <= 1.0 || m_barSpacing <= 0.0) {
        return point;
    }
    point.index = m_endIndex - (pw - pos.x()) / m_barSpacing;
    point.price = priceAtY(pos.y());
    return point;
}

QPointF ChartItem::screenPoint(const DrawingPoint &point) const
{
    return QPointF(xForIndex(point.index), yForPrice(point.price));
}

qint64 ChartItem::timeForIndex(double index) const
{
    if (m_candles.isEmpty()) {
        return 0;
    }
    const int i = qBound(0, int(std::llround(index)), int(m_candles.size()) - 1);
    return m_candles.at(i).openTime;
}

double ChartItem::indexForTime(qint64 time) const
{
    if (m_candles.isEmpty()) {
        return 0.0;
    }
    int low = 0;
    int high = int(m_candles.size()) - 1;
    while (low < high) {
        const int mid = (low + high) / 2;
        if (m_candles.at(mid).openTime < time) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    int best = low;
    if (low > 0) {
        const qint64 before = qAbs(m_candles.at(low - 1).openTime - time);
        const qint64 after = qAbs(m_candles.at(low).openTime - time);
        if (before <= after) {
            best = low - 1;
        }
    }
    return double(best);
}

void ChartItem::beginDrawAt(const QPointF &pos)
{
    const DrawingPoint point = dataPointAt(pos);

    if (m_activeTool == QLatin1String("hline")) {
        Drawing drawing;
        drawing.type = m_activeTool;
        drawing.a = point;
        drawing.b = point;
        m_drawings.append(drawing);
        m_selectedDrawing = int(m_drawings.size()) - 1;
        saveDrawings();
        emit toolFinished();
        update();
        return;
    }

    m_pendingDrawing = Drawing();
    m_pendingDrawing.type = m_activeTool;
    m_pendingDrawing.a = point;
    m_pendingDrawing.b = point;
    m_drawingPending = true;
    update();
}

void ChartItem::updatePendingDraw(const QPointF &pos)
{
    if (!m_drawingPending) {
        return;
    }
    m_pendingDrawing.b = dataPointAt(pos);
    update();
}

void ChartItem::finishDraw()
{
    if (!m_drawingPending) {
        return;
    }
    m_drawingPending = false;

    const QPointF a = screenPoint(m_pendingDrawing.a);
    const QPointF b = screenPoint(m_pendingDrawing.b);
    if (std::hypot(a.x() - b.x(), a.y() - b.y()) < 3.0) {
        update();
        return;
    }

    m_drawings.append(m_pendingDrawing);
    m_selectedDrawing = int(m_drawings.size()) - 1;
    saveDrawings();
    emit toolFinished();
    update();
}

int ChartItem::hitTest(const QPointF &pos) const
{
    constexpr double threshold = 6.0;

    const auto distanceToSegment = [](const QPointF &p, const QPointF &a, const QPointF &b) {
        const double abx = b.x() - a.x();
        const double aby = b.y() - a.y();
        const double length2 = abx * abx + aby * aby;
        if (length2 <= 0.0) {
            return std::hypot(p.x() - a.x(), p.y() - a.y());
        }
        double t = ((p.x() - a.x()) * abx + (p.y() - a.y()) * aby) / length2;
        t = qBound(0.0, t, 1.0);
        return std::hypot(p.x() - (a.x() + abx * t), p.y() - (a.y() + aby * t));
    };

    for (int i = int(m_drawings.size()) - 1; i >= 0; --i) {
        const Drawing &drawing = m_drawings.at(i);
        if (drawing.type == QLatin1String("hline")) {
            if (qAbs(yForPrice(drawing.a.price) - pos.y()) <= threshold) {
                return i;
            }
            continue;
        }

        const QPointF a = screenPoint(drawing.a);
        const QPointF b = screenPoint(drawing.b);

        if (drawing.type == QLatin1String("trendline")) {
            if (distanceToSegment(pos, a, b) <= threshold) {
                return i;
            }
        } else if (drawing.type == QLatin1String("rectangle")) {
            const double left = qMin(a.x(), b.x());
            const double right = qMax(a.x(), b.x());
            const double top = qMin(a.y(), b.y());
            const double bottom = qMax(a.y(), b.y());
            if (distanceToSegment(pos, QPointF(left, top), QPointF(right, top)) <= threshold
                || distanceToSegment(pos, QPointF(right, top), QPointF(right, bottom)) <= threshold
                || distanceToSegment(pos, QPointF(right, bottom), QPointF(left, bottom)) <= threshold
                || distanceToSegment(pos, QPointF(left, bottom), QPointF(left, top)) <= threshold) {
                return i;
            }
        } else if (drawing.type == QLatin1String("fib")) {
            const double left = qMin(a.x(), b.x());
            const double right = qMax(a.x(), b.x());
            if (pos.x() < left - threshold || pos.x() > right + threshold) {
                continue;
            }
            static const double ratios[] = { 0.0, 0.236, 0.382, 0.5, 0.618, 0.786, 1.0 };
            for (double ratio : ratios) {
                const double price = drawing.a.price + (drawing.b.price - drawing.a.price) * ratio;
                if (qAbs(yForPrice(price) - pos.y()) <= threshold) {
                    return i;
                }
            }
        }
    }
    return -1;
}

void ChartItem::syncDrawingsWithData()
{
    if (m_draggingDrawing || m_drawingPending) {
        return;
    }
    if (m_symbol != m_drawingSymbol) {
        loadDrawings();
    } else {
        remapDrawings();
    }
}

void ChartItem::loadDrawings()
{
    m_drawingSymbol = m_symbol;
    m_persistedDrawings.clear();
    m_drawings.clear();
    m_selectedDrawing = -1;

    QSettings settings;
    settings.beginGroup(QStringLiteral("drawings"));
    const QString raw = settings.value(m_symbol).toString();
    settings.endGroup();

    if (!raw.isEmpty()) {
        const QJsonDocument document = QJsonDocument::fromJson(raw.toUtf8());
        for (const QJsonValue &value : document.array()) {
            const QJsonObject object = value.toObject();
            PersistedDrawing drawing;
            drawing.type = object.value(QStringLiteral("t")).toString();
            if (drawing.type.isEmpty()) {
                continue;
            }
            drawing.time1 = qint64(object.value(QStringLiteral("t1")).toDouble());
            drawing.time2 = qint64(object.value(QStringLiteral("t2")).toDouble());
            drawing.price1 = object.value(QStringLiteral("p1")).toDouble();
            drawing.price2 = object.value(QStringLiteral("p2")).toDouble();
            m_persistedDrawings.append(drawing);
        }
    }

    remapDrawings();
}

void ChartItem::saveDrawings()
{
    QJsonArray array;
    for (const Drawing &drawing : m_drawings) {
        QJsonObject object;
        object.insert(QStringLiteral("t"), drawing.type);
        object.insert(QStringLiteral("p1"), drawing.a.price);
        object.insert(QStringLiteral("p2"), drawing.b.price);
        if (drawing.type != QLatin1String("hline")) {
            object.insert(QStringLiteral("t1"), double(timeForIndex(drawing.a.index)));
            object.insert(QStringLiteral("t2"), double(timeForIndex(drawing.b.index)));
        }
        array.append(object);
    }

    QSettings settings;
    settings.beginGroup(QStringLiteral("drawings"));
    settings.setValue(m_symbol, QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact)));
    settings.endGroup();

    m_drawingSymbol = m_symbol;
    m_persistedDrawings.clear();
    for (const Drawing &drawing : m_drawings) {
        PersistedDrawing persisted;
        persisted.type = drawing.type;
        persisted.price1 = drawing.a.price;
        persisted.price2 = drawing.b.price;
        if (drawing.type != QLatin1String("hline")) {
            persisted.time1 = timeForIndex(drawing.a.index);
            persisted.time2 = timeForIndex(drawing.b.index);
        }
        m_persistedDrawings.append(persisted);
    }
}

void ChartItem::remapDrawings()
{
    m_drawings.clear();
    m_selectedDrawing = -1;
    for (const PersistedDrawing &persisted : m_persistedDrawings) {
        Drawing drawing;
        drawing.type = persisted.type;
        drawing.a.price = persisted.price1;
        drawing.b.price = persisted.price2;
        if (persisted.type == QLatin1String("hline")) {
            drawing.a.index = 0.0;
            drawing.b.index = 0.0;
        } else {
            drawing.a.index = indexForTime(persisted.time1);
            drawing.b.index = indexForTime(persisted.time2);
        }
        m_drawings.append(drawing);
    }
    update();
}

void ChartItem::setLink(QObject *link)
{
    if (link == m_link) {
        return;
    }
    if (m_link) {
        disconnect(m_link, nullptr, this, nullptr);
    }
    m_link = link;

    if (auto *chartLink = qobject_cast<ChartLink *>(m_link)) {
        connect(chartLink, &ChartLink::viewportChanged, this, &ChartItem::applyLinkViewport);
        connect(chartLink, &ChartLink::crosshairChanged, this, &ChartItem::applyLinkCrosshair);
    }

    emit linkChanged();

    applyLinkViewport();
    applyLinkCrosshair();
}

void ChartItem::setChartId(const QString &chartId)
{
    if (chartId == m_chartId) {
        return;
    }
    m_chartId = chartId;
    emit chartIdChanged();
}

void ChartItem::publishViewport()
{
    auto *chartLink = qobject_cast<ChartLink *>(m_link);
    if (!chartLink || m_candles.isEmpty()) {
        return;
    }
    chartLink->publishViewport(m_barSpacing, m_endIndex, m_chartId);
}

void ChartItem::publishCrosshair()
{
    auto *chartLink = qobject_cast<ChartLink *>(m_link);
    if (!chartLink) {
        return;
    }
    const bool visible = m_crosshairVisible && m_hoverIndex >= 0
        && m_hoverIndex < int(m_candles.size());
    chartLink->publishCrosshair(visible,
                                visible ? m_candles.at(m_hoverIndex).openTime : 0,
                                m_crosshairPrice, m_chartId);
}

void ChartItem::applyLinkViewport()
{
    auto *chartLink = qobject_cast<ChartLink *>(m_link);
    if (!chartLink || !chartLink->syncEnabled() || !chartLink->hasViewport()) {
        return;
    }
    if (qFuzzyCompare(chartLink->barSpacing(), m_barSpacing)
        && qFuzzyCompare(chartLink->endIndex() + 1.0, m_endIndex + 1.0)) {
        return;
    }

    m_barSpacing = chartLink->barSpacing();
    m_endIndex = chartLink->endIndex();
    clampEndIndex();

    if (m_hovering) {
        updateCrosshair(m_lastHoverPos);
    }
    updateTicks();
    emit viewportChanged();
    update();
}

void ChartItem::applyLinkCrosshair()
{
    auto *chartLink = qobject_cast<ChartLink *>(m_link);
    bool show = chartLink && chartLink->syncEnabled() && chartLink->crosshairVisible()
        && chartLink->crosshairSource() != m_chartId && !m_candles.isEmpty();

    double index = 0.0;
    qreal x = 0.0;
    if (show) {
        index = indexForTime(chartLink->crosshairTime());
        x = xForIndex(index);
        // 联动时间不在当前可见区间时不绘制。
        show = x >= 0.0 && x <= plotWidth();
    }

    if (!show) {
        if (!m_linkedCrosshairVisible) {
            return;
        }
        m_linkedCrosshairVisible = false;
        if (!m_crosshairVisible) {
            m_hoverInfo.clear();
            emit hoverInfoChanged();
        }
        emit crosshairChanged();
        update();
        return;
    }

    const bool moved = !m_linkedCrosshairVisible
        || !qFuzzyCompare(x + 1.0, m_linkedCrosshairX + 1.0);

    m_linkedCrosshairX = x;
    m_linkedCrosshairVisible = true;

    const int candleIndex = qBound(0, int(std::llround(index)), int(m_candles.size()) - 1);
    m_hoverInfo = candleMap(m_candles.at(candleIndex), m_candles.at(candleIndex).close);
    emit hoverInfoChanged();

    if (moved) {
        emit crosshairChanged();
        update();
    }
}
