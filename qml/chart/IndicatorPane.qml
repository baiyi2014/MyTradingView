import QtQuick
import MyTradingView

// 副图：与主图共享视口，绘制指标折线/柱状图及数值轴。
Rectangle {
    id: pane

    property string symbol: "BTCUSDT"
    property string interval: "1h"
    property string indicatorId: ""
    property var params: ({})
    property var timeTicks: []
    property real barSpacing: 9
    property double endIndex: 0

    readonly property int valueAxisWidth: 58
    readonly property int timeAxisHeight: 22
    readonly property bool active: indicatorId !== ""

    color: Theme.panelBg
    clip: true

    Repeater {
        model: ind.valueTicks
        delegate: Rectangle {
            x: 0
            y: Math.round(modelData.y)
            width: ind.plotWidth
            height: 1
            color: Theme.grid
        }
    }

    Repeater {
        model: pane.timeTicks
        delegate: Rectangle {
            x: Math.round(modelData.x)
            y: 0
            width: 1
            height: ind.plotHeight
            color: Theme.grid
        }
    }

    IndicatorItem {
        id: ind
        anchors.fill: parent
        valueAxisWidth: pane.valueAxisWidth
        timeAxisHeight: pane.timeAxisHeight
        upColor: Theme.up
        downColor: Theme.down
        symbol: pane.symbol
        interval: pane.interval
        marketData: MarketDataHub
        indicatorId: pane.indicatorId
        params: pane.params
        barSpacing: pane.barSpacing
        endIndex: pane.endIndex
    }

    Rectangle {
        x: ind.plotWidth
        y: 0
        width: pane.valueAxisWidth
        height: ind.plotHeight
        color: Theme.panelBg

        Rectangle {
            anchors.left: parent.left
            width: 1
            height: parent.height
            color: Theme.border
        }

        Repeater {
            model: ind.valueTicks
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
    }

    Rectangle {
        x: 0
        y: ind.plotHeight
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
            model: pane.timeTicks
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

    Row {
        x: 10
        y: 6
        spacing: 12

        Text {
            text: ind.title
            color: Theme.textPrimary
            font.pixelSize: 11
            font.bold: true
            font.family: Theme.fontFamily
        }

        Repeater {
            model: ind.latestValues
            delegate: Text {
                text: modelData.name + " " + modelData.value
                color: modelData.color
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }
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
