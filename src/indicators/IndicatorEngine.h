#pragma once

#include <QColor>
#include <QString>
#include <QVariantMap>
#include <QVector>

#include "core/Candle.h"

// 指标计算结果：一条或多条输出线，histogram 表示以柱状绘制。
struct IndicatorLine
{
    QString name;
    QVector<double> values;
    QColor color;
    bool histogram = false;
};

struct IndicatorResult
{
    QString id;
    QVector<IndicatorLine> lines;
};

// 内置指标计算：MA / EMA / BOLL / VOL / MACD / RSI / KDJ。
namespace IndicatorEngine {
IndicatorResult compute(const QString &id, const QVariantMap &params, const QVector<Candle> &candles);
}
