#include "WatchlistModel.h"

#include <QSettings>
#include <QVariantMap>

#include "data/MarketDataHub.h"

namespace {

const QString kSettingsKey = QStringLiteral("watchlist/symbols");

const QStringList kDefaultSymbols = {
    QStringLiteral("BTCUSDT"),
    QStringLiteral("ETHUSDT"),
    QStringLiteral("SOLUSDT"),
    QStringLiteral("BNBUSDT"),
    QStringLiteral("XRPUSDT"),
};

} // namespace

WatchlistModel::WatchlistModel(MarketDataHub *hub, QObject *parent)
    : QAbstractListModel(parent)
    , m_hub(hub)
{
    QSettings settings;
    const QStringList symbols = settings.contains(kSettingsKey)
        ? settings.value(kSettingsKey).toStringList()
        : kDefaultSymbols;

    m_items.reserve(symbols.size());
    for (const QString &symbol : symbols) {
        const QString normalized = normalize(symbol);
        if (normalized.isEmpty()) {
            continue;
        }
        Item item;
        item.symbol = normalized;
        m_items.append(item);
    }

    if (m_hub) {
        connect(m_hub, &MarketDataHub::tickerUpdated, this,
                [this](const QString &symbol, const QVariantMap &quote) {
                    const int row = indexOf(symbol);
                    if (row < 0) {
                        return;
                    }
                    Item &item = m_items[row];
                    item.last = quote.value(QStringLiteral("last")).toDouble();
                    item.changePercent = quote.value(QStringLiteral("changePercent")).toDouble();
                    item.high = quote.value(QStringLiteral("high")).toDouble();
                    item.low = quote.value(QStringLiteral("low")).toDouble();
                    item.volume = quote.value(QStringLiteral("volume")).toDouble();

                    const QModelIndex changed = index(row);
                    emit dataChanged(changed, changed,
                                     { LastRole, ChangePercentRole, HighRole, LowRole, VolumeRole });
                });
    }

    subscribeQuotes();
}

int WatchlistModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant WatchlistModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }

    const Item &item = m_items.at(index.row());
    switch (role) {
    case SymbolRole:
        return item.symbol;
    case LastRole:
        return item.last;
    case ChangePercentRole:
        return item.changePercent;
    case HighRole:
        return item.high;
    case LowRole:
        return item.low;
    case VolumeRole:
        return item.volume;
    default:
        return {};
    }
}

QHash<int, QByteArray> WatchlistModel::roleNames() const
{
    return {
        { SymbolRole, "symbol" },
        { LastRole, "last" },
        { ChangePercentRole, "changePercent" },
        { HighRole, "high" },
        { LowRole, "low" },
        { VolumeRole, "volume" },
    };
}

bool WatchlistModel::addSymbol(const QString &symbol)
{
    const QString normalized = normalize(symbol);
    if (normalized.isEmpty() || indexOf(normalized) >= 0) {
        return false;
    }

    beginInsertRows(QModelIndex(), int(m_items.size()), int(m_items.size()));
    Item item;
    item.symbol = normalized;
    m_items.append(item);
    endInsertRows();

    save();
    subscribeQuotes();
    emit countChanged();
    return true;
}

void WatchlistModel::removeSymbol(const QString &symbol)
{
    const int row = indexOf(normalize(symbol));
    if (row < 0) {
        return;
    }

    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();

    save();
    subscribeQuotes();
    emit countChanged();
}

void WatchlistModel::moveUp(const QString &symbol)
{
    const int row = indexOf(normalize(symbol));
    if (row <= 0) {
        return;
    }

    beginMoveRows(QModelIndex(), row, row, QModelIndex(), row - 1);
    m_items.move(row, row - 1);
    endMoveRows();

    save();
    subscribeQuotes();
}

void WatchlistModel::moveDown(const QString &symbol)
{
    const int row = indexOf(normalize(symbol));
    if (row < 0 || row >= m_items.size() - 1) {
        return;
    }

    beginMoveRows(QModelIndex(), row, row, QModelIndex(), row + 2);
    m_items.move(row, row + 1);
    endMoveRows();

    save();
    subscribeQuotes();
}

QString WatchlistModel::normalize(const QString &symbol)
{
    return symbol.trimmed().toUpper();
}

int WatchlistModel::indexOf(const QString &symbol) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).symbol == symbol) {
            return i;
        }
    }
    return -1;
}

void WatchlistModel::save()
{
    QStringList symbols;
    symbols.reserve(m_items.size());
    for (const Item &item : m_items) {
        symbols.append(item.symbol);
    }

    QSettings settings;
    settings.setValue(kSettingsKey, symbols);
}

void WatchlistModel::subscribeQuotes()
{
    if (!m_hub) {
        return;
    }

    QStringList symbols;
    symbols.reserve(m_items.size());
    for (const Item &item : m_items) {
        symbols.append(item.symbol);
    }
    m_hub->setWatchSymbols(symbols);
}
