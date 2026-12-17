import QtQuick
import MyTradingView

// 图表面板：主图（K 线 + 叠加指标 + 副图指标），共享同一视口。
Rectangle {
    id: pane

    property string symbol: "BTCUSDT"
    property string interval: "1h"
    property string chartId: ""
    property bool active: false
    readonly property int priceAxisWidth: 58
    readonly property int timeAxisHeight: 22
    readonly property int subPaneHeight: 150
    readonly property bool hasSub: ChartSettings.subIndicator !== ""
    readonly property int mainHeight: hasSub ? Math.max(120, height - subPaneHeight) : height

    readonly property var activeInfo: (chart.crosshairVisible || chart.linkedCrosshairVisible)
                                      ? chart.hoverInfo : chart.lastBarInfo
    readonly property bool infoUp: {
        const info = activeInfo
        return !info || info.close === undefined ? true : info.close >= info.open
    }

    signal activated()

    function fmt(value) {
        if (value === undefined || value === null) return "—"
        if (value >= 1000) return value.toFixed(1)
        if (value >= 1) return value.toFixed(2)
        return value.toFixed(4)
    }

    function timeLabel(ms) {
        if (ms === undefined || ms === null) return ""
        const iv = pane.interval
        if (iv.endsWith("M"))
            return Qt.formatDateTime(new Date(ms), "yyyy-MM")
        if (iv.endsWith("D") || iv.endsWith("W") || iv.endsWith("d") || iv.endsWith("w"))
            return Qt.formatDateTime(new Date(ms), "yyyy-MM-dd")
        return Qt.formatDateTime(new Date(ms), "MM-dd HH:mm")
    }

    color: Theme.panelBg
    clip: true

    Item {
        id: mainArea

        width: parent.width
        height: pane.mainHeight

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
            timeAxisHeight: pane.hasSub ? 0 : pane.timeAxisHeight
            upColor: Theme.up
            downColor: Theme.down
            marketData: MarketDataHub
            symbol: pane.symbol
            interval: pane.interval
            overlays: ChartSettings.overlays
            activeTool: ChartSettings.drawingTool
            drawingColor: Theme.accent
            link: ChartLink
            chartId: pane.chartId
            onToolFinished: ChartSettings.drawingTool = ""
            onPaneActivated: pane.activated()
        }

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

        Rectangle {
            visible: !pane.hasSub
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

        Rectangle {
            visible: chart.crosshairVisible || chart.linkedCrosshairVisible
            x: Math.round(chart.crosshairVisible ? chart.crosshairX : chart.linkedCrosshairX)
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
                    return pane.timeLabel(info.time)
                }
                color: Theme.textSecondary
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }
        }

        Row {
            x: 10
            y: 27
            spacing: 12

            Repeater {
                model: chart.overlayLegend
                delegate: Text {
                    text: modelData.name + " " + modelData.value
                    color: modelData.color
                    font.pixelSize: 11
                    font.family: Theme.fontFamily
                }
            }
        }
    }

    IndicatorPane {
        visible: pane.hasSub
        y: pane.mainHeight
        width: pane.width
        height: pane.subPaneHeight
        symbol: pane.symbol
        interval: pane.interval
        indicatorId: ChartSettings.subIndicator
        params: ChartSettings.subParams[pane.subIndicator] !== undefined
                ? ChartSettings.subParams[pane.subIndicator] : ({})
        timeTicks: chart.timeTicks
        barSpacing: chart.barSpacing
        endIndex: chart.endIndex
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: pane.active ? Theme.accent : Theme.border
        border.width: 1
        z: 10
        enabled: false
    }
}
