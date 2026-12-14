pragma Singleton
import QtQuick

// 图表指标配置：主图叠加与副图选择，供图表面板和指标面板共享。
QtObject {
    property var overlays: [
        { id: "ma", params: ({ length: 20 }) },
        { id: "ema", params: ({ length: 50 }) }
    ]

    property string subIndicator: "macd"

    property string drawingTool: ""

    property var subParams: ({
        "vol": ({}),
        "macd": ({ fast: 12, slow: 26, signal: 9 }),
        "rsi": ({ length: 14 }),
        "kdj": ({ length: 9, k: 3, d: 3 })
    })
}
