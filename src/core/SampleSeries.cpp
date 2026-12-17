#include "SampleSeries.h"

#include <QDateTime>
#include <QRandomGenerator>
#include <QtMath>

namespace {

qint64 intervalToMs(const QString &interval)
{
    const QString raw = interval.trimmed();
    // 月线为 30 天近似；大写 M 表示月，小写 m 表示分钟。
    if (raw.endsWith(QLatin1Char('M'))) {
        return qint64(30) * 24 * 60 * 60 * 1000;
    }
    const QString value = raw.toLower();
    if (value.endsWith(QLatin1Char('m'))) {
        return qint64(value.chopped(1).toInt()) * 60 * 1000;
    }
    if (value.endsWith(QLatin1Char('h'))) {
        return qint64(value.chopped(1).toInt()) * 60 * 60 * 1000;
    }
    if (value.endsWith(QLatin1Char('d'))) {
        return qint64(value.chopped(1).toInt()) * 24 * 60 * 60 * 1000;
    }
    if (value.endsWith(QLatin1Char('w'))) {
        return qint64(value.chopped(1).toInt()) * 7 * 24 * 60 * 60 * 1000;
    }
    return 60 * 60 * 1000;
}

double basePrice(const QString &symbol)
{
    const QString upper = symbol.toUpper();
    if (upper.startsWith(QStringLiteral("BTC"))) {
        return 95000.0;
    }
    if (upper.startsWith(QStringLiteral("ETH"))) {
        return 3300.0;
    }
    if (upper.startsWith(QStringLiteral("BNB"))) {
        return 610.0;
    }
    if (upper.startsWith(QStringLiteral("SOL"))) {
        return 175.0;
    }
    if (upper.startsWith(QStringLiteral("XRP"))) {
        return 0.62;
    }
    return 50.0 + double(qHash(symbol) % 500);
}

} // namespace

QVector<Candle> SampleData::generate(const QString &symbol, const QString &interval, int barCount)
{
    QVector<Candle> candles;
    if (barCount <= 0) {
        return candles;
    }

    const qint64 barMs = intervalToMs(interval);
    const double base = basePrice(symbol);
    QRandomGenerator rng(quint32(qHash(symbol)) ^ quint32(qHash(interval)) ^ 0x5f3759dfu);

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 alignedNow = now - (now % barMs);

    const double volatility = 0.0035;
    double last = base;
    candles.reserve(barCount);

    for (int i = 0; i < barCount; ++i) {
        Candle candle;
        candle.openTime = alignedNow - qint64(barCount - 1 - i) * barMs;
        candle.open = last;

        const double drift = (rng.generateDouble() - 0.5) * volatility * 2.0;
        candle.close = qMax(base * 0.2, candle.open * (1.0 + drift));

        const double range = candle.open * volatility * (0.4 + rng.generateDouble() * 0.9);
        candle.high = qMax(candle.open, candle.close) + range;
        candle.low = qMin(candle.open, candle.close) - range * (0.5 + rng.generateDouble() * 0.6);
        candle.volume = 500.0 + rng.generateDouble() * 2500.0;

        last = candle.close;
        candles.append(candle);
    }

    return candles;
}
