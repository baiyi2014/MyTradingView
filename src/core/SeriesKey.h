#pragma once

#include <QMetaType>
#include <QString>

// 唯一标识一条 K 线序列。
struct SeriesKey
{
    QString symbol;
    QString interval;

    bool operator==(const SeriesKey &other) const
    {
        return symbol == other.symbol && interval == other.interval;
    }
    bool operator!=(const SeriesKey &other) const { return !(*this == other); }
};

Q_DECLARE_METATYPE(SeriesKey)
