#pragma once

#include <QObject>
#include <QString>

// 多图联动状态：共享视口（barSpacing/endIndex）与十字光标位置。
class ChartLink : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool syncEnabled READ syncEnabled WRITE setSyncEnabled NOTIFY syncEnabledChanged)
    Q_PROPERTY(bool hasViewport READ hasViewport NOTIFY viewportChanged)
    Q_PROPERTY(qreal barSpacing READ barSpacing NOTIFY viewportChanged)
    Q_PROPERTY(double endIndex READ endIndex NOTIFY viewportChanged)
    Q_PROPERTY(bool crosshairVisible READ crosshairVisible NOTIFY crosshairChanged)
    Q_PROPERTY(qint64 crosshairTime READ crosshairTime NOTIFY crosshairChanged)
    Q_PROPERTY(double crosshairPrice READ crosshairPrice NOTIFY crosshairChanged)
    Q_PROPERTY(QString crosshairSource READ crosshairSource NOTIFY crosshairChanged)

public:
    explicit ChartLink(QObject *parent = nullptr);

    bool syncEnabled() const { return m_syncEnabled; }
    void setSyncEnabled(bool enabled);

    bool hasViewport() const { return m_barSpacing > 0.0; }
    qreal barSpacing() const { return m_barSpacing; }
    double endIndex() const { return m_endIndex; }

    bool crosshairVisible() const { return m_crosshairVisible; }
    qint64 crosshairTime() const { return m_crosshairTime; }
    double crosshairPrice() const { return m_crosshairPrice; }
    QString crosshairSource() const { return m_crosshairSource; }

    Q_INVOKABLE void publishViewport(qreal barSpacing, double endIndex, const QString &source);
    Q_INVOKABLE void publishCrosshair(bool visible, qint64 time, double price, const QString &source);
    Q_INVOKABLE void resetViewport();

signals:
    void syncEnabledChanged();
    void viewportChanged();
    void crosshairChanged();

private:
    bool m_syncEnabled = true;
    qreal m_barSpacing = 0.0;
    double m_endIndex = 0.0;
    bool m_crosshairVisible = false;
    qint64 m_crosshairTime = 0;
    double m_crosshairPrice = 0.0;
    QString m_crosshairSource;
};
