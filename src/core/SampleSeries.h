#pragma once

#include <QString>
#include <QVector>

#include "Candle.h"

// M1 阶段的内置示例数据，M2 接入真实行情后仅用于离线演示。
namespace SampleData {
QVector<Candle> generate(const QString &symbol, const QString &interval, int barCount);
}
