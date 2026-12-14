#include "IndicatorItem.h"

#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGNode>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <limits>

#include "core/SampleSeries.h"
#include "data/MarketDataHub.h"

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

IndicatorItem::IndicatorItem(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

void IndicatorItem::setSymbol(const QString &symbol)
{
    const QString normalized = symbol.trimmed().toUpper();
    if (normalized == m_symbol) {
        return;
    }
    m_symbol = normalized;
    emit symbolChanged();
    resubscribe();
}

void IndicatorItem::setInterval(const QString &interval)
{
    if (interval == m_interval) {
        return;
    }
    m_interval = interval;
    emit intervalChanged();
    resubscribe();
}

QObject *IndicatorItem::marketData() const
{
    return m_hub;
}

void IndicatorItem::setMarketData(QObject *marketData)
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
                [this](const SeriesKey &key, bool) {
                    if (!m_hub || !m_subscribed || key != m_subscribedKey) {
                        return;
                    }
                    applySeries(m_hub->candles(key));
                });
        connect(m_hub, &MarketDataHub::seriesLoadFailed, this,
                [this](const SeriesKey &key) {
                    if (!m_subscribed || key != m_subscribedKey) {
                        return;
                    }
                    if (m_candles.isEmpty()) {
                        applySeries(SampleData::generate(m_symbol, m_interval, 600));
                    }
                });
    }

    emit marketDataChanged();
    resubscribe();
}

void IndicatorItem::setIndicatorId(const QString &id)
{
    if (id == m_indicatorId) {
        return;
    }
    m_indicatorId = id;
    emit indicatorChanged();
    recompute();
}

void IndicatorItem::setParams(const QVariantMap &params)
{
    if (params == m_params) {
        return;
    }
    m_params = params;
    emit indicatorChanged();
    recompute();
}

void IndicatorItem::setBarSpacing(qreal spacing)
{
    if (qFuzzyCompare(m_barSpacing, spacing)) {
        return;
    }
    m_barSpacing = qMax<qreal>(1.0, spacing);
    emit viewportChanged();
    recompute();
}

void IndicatorItem::setEndIndex(double index)
{
    if (qFuzzyCompare(m_endIndex, index)) {
        return;
    }
    m_endIndex = index;
    emit viewportChanged();
    recompute();
}

void IndicatorItem::setValueAxisWidth(qreal width)
{
    if (qFuzzyCompare(m_valueAxisWidth, width)) {
        return;
    }
    m_valueAxisWidth = width;
    emit insetsChanged();
    emit plotSizeChanged();
    recompute();
}

void IndicatorItem::setTimeAxisHeight(qreal height)
{
    if (qFuzzyCompare(m_timeAxisHeight, height)) {
        return;
    }
    m_timeAxisHeight = height;
    emit insetsChanged();
    emit plotSizeChanged();
    recompute();
}

qreal IndicatorItem::plotWidth() const
{
    return qMax<qreal>(0.0, width() - m_valueAxisWidth);
}

qreal IndicatorItem::plotHeight() const
{
    return qMax<qreal>(0.0, height() - m_timeAxisHeight);
}

void IndicatorItem::setUpColor(const QColor &color)
{
    if (m_upColor == color) {
        return;
    }
    m_upColor = color;
    emit colorsChanged();
    update();
}

void IndicatorItem::setDownColor(const QColor &color)
{
    if (m_downColor == color) {
        return;
    }
    m_downColor = color;
    emit colorsChanged();
    update();
}

void IndicatorItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    emit plotSizeChanged();
    recompute();
}

void IndicatorItem::resubscribe()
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
        applySeries(cached);
    } else {
        applySeries(SampleData::generate(m_symbol, m_interval, 600));
    }
}

void IndicatorItem::applySeries(const QVector<Candle> &candles)
{
    if (candles.isEmpty()) {
        return;
    }
    if (m_endIndex <= 0.0) {
        m_endIndex = double(candles.size()) + 2.0;
    }
    m_candles = candles;
    recompute();
}

void IndicatorItem::recompute()
{
    m_result = IndicatorEngine::compute(m_indicatorId, m_params, m_candles);
    m_valueTicks.clear();
    m_latestValues.clear();

    if (m_candles.isEmpty() || m_indicatorId.isEmpty() || m_result.lines.isEmpty()) {
        m_viewMin = 0.0;
        m_viewMax = 1.0;
        m_title.clear();
        emit ticksChanged();
        emit infoChanged();
        update();
        return;
    }

    const double pw = plotWidth();
    const int count = m_candles.size();
    int first = 0;
    int last = count - 1;
    if (pw > 1.0 && m_endIndex > 0.0) {
        first = qMax(0, int(std::floor(m_endIndex - pw / m_barSpacing)) - 1);
        last = qMin(count - 1, int(std::ceil(m_endIndex)) + 1);
    }
    if (last < first) {
        first = 0;
        last = count - 1;
    }

    double low = std::numeric_limits<double>::max();
    double high = std::numeric_limits<double>::lowest();
    bool hasHistogram = false;
    for (const IndicatorLine &line : m_result.lines) {
        hasHistogram = hasHistogram || line.histogram;
        for (int i = first; i <= last && i < line.values.size(); ++i) {
            const double value = line.values.at(i);
            if (!std::isfinite(value)) {
                continue;
            }
            low = qMin(low, value);
            high = qMax(high, value);
        }
    }
    if (!(high > low)) {
        low = -1.0;
        high = 1.0;
    }
    if (hasHistogram) {
        low = qMin(low, 0.0);
        high = qMax(high, 0.0);
    }

    const double padding = (high - low) * 0.1;
    m_viewMin = low - padding;
    m_viewMax = high + padding;

    const double step = niceStep((m_viewMax - m_viewMin) / 4.0);
    m_valueDecimals = decimalsForStep(step);
    for (double value = std::ceil(m_viewMin / step) * step;
         value <= m_viewMax + step * 1e-6; value += step) {
        QVariantMap tick;
        tick.insert(QStringLiteral("value"), value);
        tick.insert(QStringLiteral("label"), QString::number(value, 'f', m_valueDecimals));
        tick.insert(QStringLiteral("y"), yForValue(value));
        m_valueTicks.append(tick);
    }

    const int lastIndex = count - 1;
    for (const IndicatorLine &line : m_result.lines) {
        if (lastIndex >= line.values.size()) {
            continue;
        }
        const double value = line.values.at(lastIndex);
        if (!std::isfinite(value)) {
            continue;
        }
        QVariantMap entry;
        entry.insert(QStringLiteral("name"), line.name);
        entry.insert(QStringLiteral("color"), line.color);
        entry.insert(QStringLiteral("value"), QString::number(value, 'f', m_valueDecimals));
        m_latestValues.append(entry);
    }

    if (m_indicatorId == QLatin1String("macd")) {
        m_title = QStringLiteral("MACD (%1, %2, %3)")
                      .arg(m_params.value(QStringLiteral("fast"), 12).toInt())
                      .arg(m_params.value(QStringLiteral("slow"), 26).toInt())
                      .arg(m_params.value(QStringLiteral("signal"), 9).toInt());
    } else if (m_indicatorId == QLatin1String("rsi")) {
        m_title = QStringLiteral("RSI (%1)").arg(m_params.value(QStringLiteral("length"), 14).toInt());
    } else if (m_indicatorId == QLatin1String("kdj")) {
        m_title = QStringLiteral("KDJ (%1, %2, %3)")
                      .arg(m_params.value(QStringLiteral("length"), 9).toInt())
                      .arg(m_params.value(QStringLiteral("k"), 3).toInt())
                      .arg(m_params.value(QStringLiteral("d"), 3).toInt());
    } else {
        m_title = m_indicatorId.toUpper();
    }

    emit ticksChanged();
    emit infoChanged();
    update();
}

QSGNode *IndicatorItem::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    QSGNode *root = oldNode;
    if (!root) {
        root = new QSGNode;
    }
    while (QSGNode *child = root->firstChild()) {
        root->removeChildNode(child);
        delete child;
    }

    const double pw = plotWidth();
    const double ph = plotHeight();
    if (m_candles.isEmpty() || m_result.lines.isEmpty() || pw <= 1.0 || ph <= 1.0) {
        return root;
    }

    const double firstD = m_endIndex - pw / m_barSpacing;
    const int first = qMax(0, int(std::floor(firstD)) - 1);
    const int last = qMin(int(m_candles.size()) - 1, int(std::ceil(m_endIndex)) + 1);
    const double barWidth = qMax(1.0, m_barSpacing * 0.6);

    QVector<QPointF> upBars;
    QVector<QPointF> downBars;
    QVector<QPointF> lineVertices;

    for (const IndicatorLine &line : m_result.lines) {
        if (line.histogram) {
            for (int i = first; i <= last && i < line.values.size(); ++i) {
                const double value = line.values.at(i);
                if (!std::isfinite(value)) {
                    continue;
                }
                const double x = xForIndex(i);
                const double baseY = qBound(0.0, yForValue(0.0), ph);
                const double valueY = qBound(0.0, yForValue(value), ph);
                const double top = qMin(baseY, valueY);
                const double height = qMax(1.0, qAbs(valueY - baseY));

                bool up = value >= 0.0;
                if (m_indicatorId == QLatin1String("vol") && i < m_candles.size()) {
                    up = m_candles.at(i).close >= m_candles.at(i).open;
                }
                appendRect(up ? upBars : downBars, x - barWidth / 2.0, top, barWidth, height);
            }
        } else {
            lineVertices.clear();
            for (int i = first; i <= last && i < line.values.size(); ++i) {
                const double value = line.values.at(i);
                if (!std::isfinite(value)) {
                    continue;
                }
                lineVertices.append(QPointF(xForIndex(i), yForValue(value)));
            }
            if (lineVertices.size() < 2) {
                continue;
            }
            auto *lineNode = new QSGGeometryNode;
            syncGeometryNode(lineNode, lineVertices, line.color, QSGGeometry::DrawLineStrip);
            root->appendChildNode(lineNode);
        }
    }

    if (!upBars.isEmpty()) {
        auto *node = new QSGGeometryNode;
        syncGeometryNode(node, upBars, m_upColor);
        root->appendChildNode(node);
    }
    if (!downBars.isEmpty()) {
        auto *node = new QSGGeometryNode;
        syncGeometryNode(node, downBars, m_downColor);
        root->appendChildNode(node);
    }

    return root;
}

double IndicatorItem::xForIndex(double index) const
{
    return plotWidth() - (m_endIndex - index) * m_barSpacing;
}

double IndicatorItem::yForValue(double value) const
{
    const double range = m_viewMax - m_viewMin;
    if (range <= 0.0) {
        return plotHeight() / 2.0;
    }
    return plotHeight() * (1.0 - (value - m_viewMin) / range);
}
