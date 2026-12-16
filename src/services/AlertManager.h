#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QVector>

class MarketDataHub;

// 价格提醒：上穿/下穿判定、触发通知与本地持久化。
class AlertManager : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        SymbolRole = Qt::UserRole + 1,
        ConditionRole,
        PriceRole,
        EnabledRole,
        TriggeredRole,
    };

    explicit AlertManager(MarketDataHub *hub, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE bool addAlert(const QString &symbol, const QString &condition, double price);
    Q_INVOKABLE void removeAlert(int row);
    Q_INVOKABLE void setEnabled(int row, bool enabled);

signals:
    void countChanged();
    void alertTriggered(const QString &symbol, const QString &condition, double price,
                        double lastPrice);

private:
    struct Alert
    {
        QString symbol;
        QString condition; // "above" / "below"
        double price = 0.0;
        bool enabled = true;
        qint64 triggeredAt = 0;
    };

    void load();
    void save();
    void subscribeSymbols();
    void handleQuote(const QString &symbol, double lastPrice);

    QVector<Alert> m_alerts;
    QHash<QString, double> m_lastPrices;
    MarketDataHub *m_hub = nullptr;
};
