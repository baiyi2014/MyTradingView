#pragma once

#include <QtGlobal>

// 单根 K 线数据，时间为 UTC 毫秒。
struct Candle
{
    qint64 openTime = 0;
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    double volume = 0.0;
};
