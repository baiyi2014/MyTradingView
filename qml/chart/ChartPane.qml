import QtQuick
import MyTradingView

// M0 占位图表区域：网格 + 品种信息，M1 替换为 SceneGraph 渲染的 ChartItem。
Rectangle {
    id: pane

    property string symbol: "BTCUSDT"
    property string interval: "1h"

    color: Theme.panelBg

    Canvas {
        id: gridCanvas
        anchors.fill: parent
        antialiasing: false

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.strokeStyle = Theme.grid
            ctx.lineWidth = 1

            const stepX = 88
            const stepY = 64
            for (let x = stepX; x < width; x += stepX) {
                ctx.beginPath()
                ctx.moveTo(x, 0)
                ctx.lineTo(x, height)
                ctx.stroke()
            }
            for (let y = stepY; y < height; y += stepY) {
                ctx.beginPath()
                ctx.moveTo(0, y)
                ctx.lineTo(width, y)
                ctx.stroke()
            }
        }

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        Connections {
            target: Theme
            function onDarkChanged() { gridCanvas.requestPaint() }
        }
    }

    Text {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 12
        text: pane.symbol + " · " + pane.interval
        color: Theme.textSecondary
        font.pixelSize: 12
        font.family: Theme.fontFamily
    }

    Column {
        anchors.centerIn: parent
        spacing: 8

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("图表区域")
            color: Theme.textPrimary
            font.pixelSize: 16
            font.bold: true
            font.family: Theme.fontFamily
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("K 线渲染将在 M1 阶段接入")
            color: Theme.textSecondary
            font.pixelSize: 12
            font.family: Theme.fontFamily
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: Theme.border
        border.width: 1
    }
}
