import QtQuick
import MyTradingView

// 图表面板：SceneGraph K 线 + 网格 + 价格轴/时间轴 + 十字光标与图例。
Rectangle {
    id: pane

    property string symbol: "BTCUSDT"
    property string interval: "1h"
    readonly property int priceAxisWidth: 58
    readonly property int timeAxisHeight: 22

    readonly property var activeInfo: chart.crosshairVisible ? chart.hoverInfo : chart.lastBarInfo
    readonly property bool infoUp: {
        const info = activeInfo
        return !info || info.close === undefined ? true : info.close >= info.open
    }

    function fmt(value) {
        if (value === undefined || value === null) return "—"
        if (value >= 1000) return value.toFixed(1)
        if (value >= 1) return value.toFixed(2)
        return value.toFixed(4)
    }

    color: Theme.panelBg
    clip: true

    onSymbolChanged: chart.loadDemoData(symbol, interval, 600)
    onIntervalChanged: chart.loadDemoData(symbol, interval, 600)

    // 网格位于 K 线之下
    Repeater {
        model: chart.priceTicks
        delegate: Rectangle {
            x: 0
            y: Math.round(modelData.y)
            width: chart.plotWidth
            height: 1
            color: Theme.grid
        }
    }

    Repeater {
        model: chart.timeTicks
        delegate: Rectangle {
            x: Math.round(modelData.x)
            y: 0
            width: 1
            height: chart.plotHeight
            color: Theme.grid
        }
    }

    ChartItem {
        id: chart
        anchors.fill: parent
        priceAxisWidth: pane.priceAxisWidth
        timeAxisHeight: pane.timeAxisHeight
        upColor: Theme.up
        downColor: Theme.down

        Component.onCompleted: loadDemoData(pane.symbol, pane.interval, 600)
    }

    // 价格轴
    Rectangle {
        x: chart.plotWidth
        y: 0
        width: pane.priceAxisWidth
        height: chart.plotHeight
        color: Theme.panelBg

        Rectangle {
            anchors.left: parent.left
            width: 1
            height: parent.height
            color: Theme.border
        }

        Repeater {
            model: chart.priceTicks
            delegate: Text {
                anchors.right: parent.right
                anchors.rightMargin: 8
                y: Math.round(modelData.y) - height / 2
                text: modelData.label
                color: Theme.textSecondary
                font.pixelSize: 10
                font.family: Theme.fontFamily
            }
        }

        Rectangle {
            visible: chart.crosshairVisible
            x: 1
            y: Math.round(chart.crosshairY) - height / 2
            width: parent.width - 1
            height: 18
            radius: 2
            color: Theme.textSecondary

            Text {
                anchors.centerIn: parent
                text: chart.crosshairPriceLabel
                color: Theme.windowBg
                font.pixelSize: 10
                font.bold: true
                font.family: Theme.fontFamily
            }
        }
    }

    // 时间轴
    Rectangle {
        x: 0
        y: chart.plotHeight
        width: pane.width
        height: pane.timeAxisHeight
        color: Theme.panelBg

        Rectangle {
            anchors.top: parent.top
            width: parent.width
            height: 1
            color: Theme.border
        }

        Repeater {
            model: chart.timeTicks
            delegate: Text {
                x: Math.round(modelData.x) - width / 2
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.label
                color: Theme.textSecondary
                font.pixelSize: 10
                font.family: Theme.fontFamily
            }
        }
    }

    // 十字光标
    Rectangle {
        visible: chart.crosshairVisible
        x: Math.round(chart.crosshairX)
        y: 0
        width: 1
        height: chart.plotHeight
        color: Theme.textSecondary
        opacity: 0.65
    }

    Rectangle {
        visible: chart.crosshairVisible
        x: 0
        y: Math.round(chart.crosshairY)
        width: chart.plotWidth
        height: 1
        color: Theme.textSecondary
        opacity: 0.65
    }

    // 图例：悬浮时显示光标处 K 线，否则显示最新一根
    Row {
        x: 10
        y: 8
        spacing: 12

        Text {
            text: pane.symbol + " · " + pane.interval
            color: Theme.textPrimary
            font.pixelSize: 12
            font.bold: true
            font.family: Theme.fontFamily
        }

        Text {
            text: {
                const info = pane.activeInfo
                if (!info || info.open === undefined) return ""
                return "O " + pane.fmt(info.open) + "  H " + pane.fmt(info.high)
                     + "  L " + pane.fmt(info.low) + "  C " + pane.fmt(info.close)
            }
            color: pane.infoUp ? Theme.up : Theme.down
            font.pixelSize: 11
            font.family: Theme.fontFamily
        }

        Text {
            text: {
                const info = pane.activeInfo
                if (!info || info.time === undefined) return ""
                return Qt.formatDateTime(new Date(info.time), "MM-dd HH:mm")
            }
            color: Theme.textSecondary
            font.pixelSize: 11
            font.family: Theme.fontFamily
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: Theme.border
        border.width: 1
        z: 10
        enabled: false
    }
}
