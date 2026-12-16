pragma Singleton
import QtQuick
import QtCore

// 图表指标配置：主图叠加与副图选择，供图表面板和指标面板共享。
QtObject {
    id: chartSettings

    property Settings store: Settings {
        category: "indicators"
        property string overlaysJson: ""
        property string subIndicator: "macd"
    }

    function defaultOverlays() {
        return [
            { id: "ma", params: ({ length: 20 }) },
            { id: "ema", params: ({ length: 50 }) }
        ]
    }

    function restoreOverlays(text) {
        if (!text) return defaultOverlays()
        try {
            const list = JSON.parse(text)
            if (Array.isArray(list)) {
                const valid = list.filter(item => item && item.id)
                if (valid.length > 0 || list.length === 0) return valid
            }
        } catch (error) {
            console.warn("ChartSettings: 指标配置解析失败", error)
        }
        return defaultOverlays()
    }

    property var overlays: defaultOverlays()

    Component.onCompleted: overlays = restoreOverlays(store.overlaysJson)

    onOverlaysChanged: store.overlaysJson = JSON.stringify(overlays)

    property string subIndicator: store.subIndicator

    onSubIndicatorChanged: store.subIndicator = subIndicator

    property string drawingTool: ""

    property var subParams: ({
        "vol": ({}),
        "macd": ({ fast: 12, slow: 26, signal: 9 }),
        "rsi": ({ length: 14 }),
        "kdj": ({ length: 9, k: 3, d: 3 })
    })
}
