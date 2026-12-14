#include "IndicatorEngine.h"

#include <QtMath>

#include <limits>

namespace {

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

QVector<double> closes(const QVector<Candle> &candles)
{
    QVector<double> out;
    out.reserve(candles.size());
    for (const Candle &candle : candles) {
        out.append(candle.close);
    }
    return out;
}

QVector<double> sma(const QVector<double> &source, int length)
{
    QVector<double> out(source.size(), kNaN);
    if (length <= 0) {
        return out;
    }
    double sum = 0.0;
    for (int i = 0; i < source.size(); ++i) {
        sum += source.at(i);
        if (i >= length) {
            sum -= source.at(i - length);
        }
        if (i >= length - 1) {
            out[i] = sum / length;
        }
    }
    return out;
}

QVector<double> ema(const QVector<double> &source, int length)
{
    QVector<double> out(source.size(), kNaN);
    if (length <= 0 || source.isEmpty()) {
        return out;
    }
    const double alpha = 2.0 / (length + 1.0);
    double previous = kNaN;
    for (int i = 0; i < source.size(); ++i) {
        const double value = source.at(i);
        if (!std::isfinite(value)) {
            continue;
        }
        previous = std::isfinite(previous) ? previous + (value - previous) * alpha : value;
        out[i] = previous;
    }
    return out;
}

int intParam(const QVariantMap &params, const QString &key, int fallback)
{
    const int value = params.value(key, fallback).toInt();
    return value > 0 ? value : fallback;
}

} // namespace

IndicatorResult IndicatorEngine::compute(const QString &id, const QVariantMap &params,
                                         const QVector<Candle> &candles)
{
    IndicatorResult result;
    result.id = id;
    if (candles.isEmpty()) {
        return result;
    }

    const QVector<double> price = closes(candles);
    const int count = candles.size();

    if (id == QLatin1String("ma")) {
        const int length = intParam(params, QStringLiteral("length"), 20);
        IndicatorLine line;
        line.name = QStringLiteral("MA%1").arg(length);
        line.color = QColor(QStringLiteral("#f6c343"));
        line.values = sma(price, length);
        result.lines.append(line);
    } else if (id == QLatin1String("ema")) {
        const int length = intParam(params, QStringLiteral("length"), 20);
        IndicatorLine line;
        line.name = QStringLiteral("EMA%1").arg(length);
        line.color = QColor(QStringLiteral("#ab47bc"));
        line.values = ema(price, length);
        result.lines.append(line);
    } else if (id == QLatin1String("boll")) {
        const int length = intParam(params, QStringLiteral("length"), 20);
        const double mult = params.value(QStringLiteral("mult"), 2.0).toDouble();
        const QVector<double> mid = sma(price, length);
        QVector<double> upper(count, kNaN);
        QVector<double> lower(count, kNaN);
        for (int i = 0; i < count; ++i) {
            if (!std::isfinite(mid.at(i))) {
                continue;
            }
            double variance = 0.0;
            for (int j = i - length + 1; j <= i; ++j) {
                const double diff = price.at(j) - mid.at(i);
                variance += diff * diff;
            }
            const double deviation = std::sqrt(variance / length) * mult;
            upper[i] = mid.at(i) + deviation;
            lower[i] = mid.at(i) - deviation;
        }
        IndicatorLine midLine;
        midLine.name = QStringLiteral("BOLL");
        midLine.color = QColor(QStringLiteral("#f6c343"));
        midLine.values = mid;
        result.lines.append(midLine);

        IndicatorLine upperLine;
        upperLine.name = QStringLiteral("UB");
        upperLine.color = QColor(QStringLiteral("#42a5f5"));
        upperLine.values = upper;
        result.lines.append(upperLine);

        IndicatorLine lowerLine;
        lowerLine.name = QStringLiteral("LB");
        lowerLine.color = QColor(QStringLiteral("#42a5f5"));
        lowerLine.values = lower;
        result.lines.append(lowerLine);
    } else if (id == QLatin1String("vol")) {
        IndicatorLine line;
        line.name = QStringLiteral("VOL");
        line.color = QColor(QStringLiteral("#8b94a7"));
        line.histogram = true;
        line.values.reserve(count);
        for (const Candle &candle : candles) {
            line.values.append(candle.volume);
        }
        result.lines.append(line);
    } else if (id == QLatin1String("macd")) {
        const int fast = intParam(params, QStringLiteral("fast"), 12);
        const int slow = intParam(params, QStringLiteral("slow"), 26);
        const int signalLength = intParam(params, QStringLiteral("signal"), 9);
        const QVector<double> fastEma = ema(price, fast);
        const QVector<double> slowEma = ema(price, slow);
        QVector<double> diff(count, kNaN);
        for (int i = 0; i < count; ++i) {
            if (std::isfinite(fastEma.at(i)) && std::isfinite(slowEma.at(i))) {
                diff[i] = fastEma.at(i) - slowEma.at(i);
            }
        }
        const QVector<double> signal = ema(diff, signalLength);
        QVector<double> histogram(count, kNaN);
        for (int i = 0; i < count; ++i) {
            if (std::isfinite(diff.at(i)) && std::isfinite(signal.at(i))) {
                histogram[i] = diff.at(i) - signal.at(i);
            }
        }

        IndicatorLine macdLine;
        macdLine.name = QStringLiteral("MACD");
        macdLine.color = QColor(QStringLiteral("#42a5f5"));
        macdLine.values = diff;
        result.lines.append(macdLine);

        IndicatorLine signalLine;
        signalLine.name = QStringLiteral("DEA");
        signalLine.color = QColor(QStringLiteral("#ffa726"));
        signalLine.values = signal;
        result.lines.append(signalLine);

        IndicatorLine histogramLine;
        histogramLine.name = QStringLiteral("HIST");
        histogramLine.color = QColor(QStringLiteral("#8b94a7"));
        histogramLine.histogram = true;
        histogramLine.values = histogram;
        result.lines.append(histogramLine);
    } else if (id == QLatin1String("rsi")) {
        const int length = intParam(params, QStringLiteral("length"), 14);
        QVector<double> values(count, kNaN);
        double avgGain = 0.0;
        double avgLoss = 0.0;
        for (int i = 1; i < count; ++i) {
            const double change = price.at(i) - price.at(i - 1);
            const double gain = qMax(change, 0.0);
            const double loss = qMax(-change, 0.0);
            if (i < length + 1) {
                avgGain += gain;
                avgLoss += loss;
                if (i == length) {
                    avgGain /= length;
                    avgLoss /= length;
                    values[i] = avgLoss > 0.0 ? 100.0 - 100.0 / (1.0 + avgGain / avgLoss) : 100.0;
                }
            } else {
                avgGain = (avgGain * (length - 1) + gain) / length;
                avgLoss = (avgLoss * (length - 1) + loss) / length;
                values[i] = avgLoss > 0.0 ? 100.0 - 100.0 / (1.0 + avgGain / avgLoss) : 100.0;
            }
        }
        IndicatorLine line;
        line.name = QStringLiteral("RSI%1").arg(length);
        line.color = QColor(QStringLiteral("#b388ff"));
        line.values = values;
        result.lines.append(line);
    } else if (id == QLatin1String("kdj")) {
        const int length = intParam(params, QStringLiteral("length"), 9);
        const int kPeriod = intParam(params, QStringLiteral("k"), 3);
        const int dPeriod = intParam(params, QStringLiteral("d"), 3);
        QVector<double> kValues(count, kNaN);
        QVector<double> dValues(count, kNaN);
        QVector<double> jValues(count, kNaN);
        double previousK = 50.0;
        double previousD = 50.0;
        for (int i = 0; i < count; ++i) {
            const int start = qMax(0, i - length + 1);
            double highest = candles.at(start).high;
            double lowest = candles.at(start).low;
            for (int j = start + 1; j <= i; ++j) {
                highest = qMax(highest, candles.at(j).high);
                lowest = qMin(lowest, candles.at(j).low);
            }
            const double range = highest - lowest;
            const double rsv = range > 0.0 ? (price.at(i) - lowest) / range * 100.0 : 50.0;
            previousK = (previousK * (kPeriod - 1) + rsv) / kPeriod;
            previousD = (previousD * (dPeriod - 1) + previousK) / dPeriod;
            kValues[i] = previousK;
            dValues[i] = previousD;
            jValues[i] = 3.0 * previousK - 2.0 * previousD;
        }

        IndicatorLine kLine;
        kLine.name = QStringLiteral("K");
        kLine.color = QColor(QStringLiteral("#42a5f5"));
        kLine.values = kValues;
        result.lines.append(kLine);

        IndicatorLine dLine;
        dLine.name = QStringLiteral("D");
        dLine.color = QColor(QStringLiteral("#ffa726"));
        dLine.values = dValues;
        result.lines.append(dLine);

        IndicatorLine jLine;
        jLine.name = QStringLiteral("J");
        jLine.color = QColor(QStringLiteral("#ab47bc"));
        jLine.values = jValues;
        result.lines.append(jLine);
    }

    return result;
}
