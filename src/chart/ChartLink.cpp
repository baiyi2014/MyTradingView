#include "ChartLink.h"

#include <QSettings>

ChartLink::ChartLink(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    m_syncEnabled = settings.value(QStringLiteral("chart/linkEnabled"), true).toBool();
}

void ChartLink::setSyncEnabled(bool enabled)
{
    if (enabled == m_syncEnabled) {
        return;
    }
    m_syncEnabled = enabled;

    QSettings settings;
    settings.setValue(QStringLiteral("chart/linkEnabled"), enabled);

    emit syncEnabledChanged();
}

void ChartLink::publishViewport(qreal barSpacing, double endIndex, const QString &)
{
    if (!m_syncEnabled || barSpacing <= 0.0) {
        return;
    }
    if (qFuzzyCompare(barSpacing, m_barSpacing) && qFuzzyCompare(endIndex + 1.0, m_endIndex + 1.0)) {
        return;
    }
    m_barSpacing = barSpacing;
    m_endIndex = endIndex;
    emit viewportChanged();
}

void ChartLink::publishCrosshair(bool visible, qint64 time, double price, const QString &source)
{
    if (!m_syncEnabled) {
        return;
    }
    if (visible == m_crosshairVisible && time == m_crosshairTime && source == m_crosshairSource
        && qFuzzyCompare(price + 1.0, m_crosshairPrice + 1.0)) {
        return;
    }
    m_crosshairVisible = visible;
    m_crosshairTime = time;
    m_crosshairPrice = price;
    m_crosshairSource = source;
    emit crosshairChanged();
}

void ChartLink::resetViewport()
{
    m_barSpacing = 0.0;
    m_endIndex = 0.0;
    m_crosshairVisible = false;
    m_crosshairTime = 0;
    m_crosshairPrice = 0.0;
    m_crosshairSource.clear();
    emit crosshairChanged();
    emit viewportChanged();
}
