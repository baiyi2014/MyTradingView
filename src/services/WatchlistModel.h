#pragma once

#include <QAbstractListModel>
#include <QVector>

class MarketDataHub;

// 自选列表模型：品种 + 实时报价，支持增删、排序与本地持久化。
class WatchlistModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        SymbolRole = Qt::UserRole + 1,
        LastRole,
        ChangePercentRole,
        HighRole,
        LowRole,
        VolumeRole,
    };

    explicit WatchlistModel(MarketDataHub *hub, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE bool addSymbol(const QString &symbol);
    Q_INVOKABLE void removeSymbol(const QString &symbol);
    Q_INVOKABLE void moveUp(const QString &symbol);
    Q_INVOKABLE void moveDown(const QString &symbol);

signals:
    void countChanged();

private:
    struct Item
    {
        QString symbol;
        double last = 0.0;
        double changePercent = 0.0;
        double high = 0.0;
        double low = 0.0;
        double volume = 0.0;
    };

    static QString normalize(const QString &symbol);
    int indexOf(const QString &symbol) const;
    void save();
    void subscribeQuotes();

    QVector<Item> m_items;
    MarketDataHub *m_hub = nullptr;
};
