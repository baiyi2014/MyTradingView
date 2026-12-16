#include "AlertManager.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QVariantMap>

#include "data/MarketDataHub.h"

namespace {

const QString kSettingsKey = QStringLiteral("alerts/list");

QString normalizeSymbol(const QString &symbol)
{
    return symbol.trimmed().toUpper();
}

} // namespace

AlertManager::AlertManager(MarketDataHub *hub, QObject *parent)
    : QAbstractListModel(parent)
    , m_hub(hub)
{
    load();

    if (m_hub) {
        connect(m_hub, &MarketDataHub::tickerUpdated, this,
                [this](const QString &symbol, const QVariantMap &quote) {
                    handleQuote(symbol, quote.value(QStringLiteral("last")).toDouble());
                });
    }

    subscribeSymbols();
}

int AlertManager::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_alerts.size());
}

QVariant AlertManager::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_alerts.size()) {
        return {};
    }

    const Alert &alert = m_alerts.at(index.row());
    switch (role) {
    case SymbolRole:
        return alert.symbol;
    case ConditionRole:
        return alert.condition;
    case PriceRole:
        return alert.price;
    case EnabledRole:
        return alert.enabled;
    case TriggeredRole:
        return alert.triggeredAt;
    default:
        return {};
    }
}

QHash<int, QByteArray> AlertManager::roleNames() const
{
    return {
        { SymbolRole, "symbol" },
        { ConditionRole, "condition" },
        { PriceRole, "price" },
        { EnabledRole, "enabled" },
        { TriggeredRole, "triggeredAt" },
    };
}

bool AlertManager::addAlert(const QString &symbol, const QString &condition, double price)
{
    const QString normalized = normalizeSymbol(symbol);
    if (normalized.isEmpty() || price <= 0.0) {
        return false;
    }
    if (condition != QLatin1String("above") && condition != QLatin1String("below")) {
        return false;
    }

    for (const Alert &alert : m_alerts) {
        if (alert.symbol == normalized && alert.condition == condition
            && qFuzzyCompare(alert.price, price)) {
            return false;
        }
    }

    Alert alert;
    alert.symbol = normalized;
    alert.condition = condition;
    alert.price = price;

    beginInsertRows(QModelIndex(), int(m_alerts.size()), int(m_alerts.size()));
    m_alerts.append(alert);
    endInsertRows();

    save();
    subscribeSymbols();
    emit countChanged();
    return true;
}

void AlertManager::removeAlert(int row)
{
    if (row < 0 || row >= m_alerts.size()) {
        return;
    }

    beginRemoveRows(QModelIndex(), row, row);
    m_alerts.removeAt(row);
    endRemoveRows();

    save();
    subscribeSymbols();
    emit countChanged();
}

void AlertManager::setEnabled(int row, bool enabled)
{
    if (row < 0 || row >= m_alerts.size()) {
        return;
    }

    Alert &alert = m_alerts[row];
    if (alert.enabled == enabled) {
        return;
    }
    alert.enabled = enabled;
    if (enabled) {
        alert.triggeredAt = 0;
    }

    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, { EnabledRole, TriggeredRole });
    save();
}

void AlertManager::handleQuote(const QString &symbol, double lastPrice)
{
    const QString normalized = normalizeSymbol(symbol);
    const double previous = m_lastPrices.value(normalized, 0.0);
    m_lastPrices.insert(normalized, lastPrice);

    // 首个报价只作为基线，无法判断穿越方向。
    if (previous <= 0.0 || lastPrice <= 0.0) {
        return;
    }

    bool changed = false;
    for (int row = 0; row < m_alerts.size(); ++row) {
        Alert &alert = m_alerts[row];
        if (!alert.enabled || alert.symbol != normalized) {
            continue;
        }

        const bool crossed = alert.condition == QLatin1String("above")
            ? (previous < alert.price && lastPrice >= alert.price)
            : (previous > alert.price && lastPrice <= alert.price);
        if (!crossed) {
            continue;
        }

        alert.enabled = false;
        alert.triggeredAt = QDateTime::currentMSecsSinceEpoch();
        const QModelIndex changedIndex = index(row);
        emit dataChanged(changedIndex, changedIndex, { EnabledRole, TriggeredRole });
        emit alertTriggered(alert.symbol, alert.condition, alert.price, lastPrice);
        changed = true;
    }

    if (changed) {
        save();
    }
}

void AlertManager::load()
{
    QSettings settings;
    const QString raw = settings.value(kSettingsKey).toString();
    if (raw.isEmpty()) {
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(raw.toUtf8());
    for (const QJsonValue &value : document.array()) {
        const QJsonObject object = value.toObject();
        Alert alert;
        alert.symbol = normalizeSymbol(object.value(QStringLiteral("symbol")).toString());
        alert.condition = object.value(QStringLiteral("condition")).toString();
        alert.price = object.value(QStringLiteral("price")).toDouble();
        alert.enabled = object.value(QStringLiteral("enabled")).toBool(true);
        alert.triggeredAt = qint64(object.value(QStringLiteral("triggeredAt")).toDouble());
        if (alert.symbol.isEmpty() || alert.price <= 0.0
            || (alert.condition != QLatin1String("above")
                && alert.condition != QLatin1String("below"))) {
            continue;
        }
        m_alerts.append(alert);
    }
}

void AlertManager::save()
{
    QJsonArray array;
    for (const Alert &alert : m_alerts) {
        QJsonObject object;
        object.insert(QStringLiteral("symbol"), alert.symbol);
        object.insert(QStringLiteral("condition"), alert.condition);
        object.insert(QStringLiteral("price"), alert.price);
        object.insert(QStringLiteral("enabled"), alert.enabled);
        object.insert(QStringLiteral("triggeredAt"), double(alert.triggeredAt));
        array.append(object);
    }

    QSettings settings;
    settings.setValue(kSettingsKey,
                      QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact)));
}

void AlertManager::subscribeSymbols()
{
    if (!m_hub) {
        return;
    }

    QStringList symbols;
    symbols.reserve(m_alerts.size());
    for (const Alert &alert : m_alerts) {
        if (!symbols.contains(alert.symbol)) {
            symbols.append(alert.symbol);
        }
    }
    m_hub->setAlertSymbols(symbols);
}
