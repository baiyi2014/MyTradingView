import QtQuick
import QtQuick.Controls
import MyTradingView

// 左侧绘图工具栏：趋势线、水平线、矩形、斐波那契回撤。
Rectangle {
    id: bar

    implicitWidth: 44
    color: Theme.panelBg

    readonly property var tools: [
        { id: "", glyph: "↖", label: qsTr("光标") },
        { id: "trendline", glyph: "／", label: qsTr("趋势线") },
        { id: "hline", glyph: "─", label: qsTr("水平线") },
        { id: "rectangle", glyph: "▭", label: qsTr("矩形") },
        { id: "fib", glyph: "F", label: qsTr("斐波那契回撤") }
    ]

    Column {
        anchors.top: parent.top
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 4

        Repeater {
            model: bar.tools

            delegate: Rectangle {
                id: toolItem
                width: 32
                height: 32
                radius: Theme.radius
                color: ChartSettings.drawingTool === modelData.id
                       ? Theme.accent
                       : (toolHover.containsMouse ? Theme.panelAltBg : "transparent")

                Text {
                    anchors.centerIn: parent
                    text: modelData.glyph
                    color: ChartSettings.drawingTool === modelData.id ? "#ffffff" : Theme.textPrimary
                    font.pixelSize: 14
                    font.family: Theme.fontFamily
                }

                MouseArea {
                    id: toolHover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: ChartSettings.drawingTool = modelData.id
                }

                ToolTip.visible: toolHover.containsMouse
                ToolTip.delay: 500
                ToolTip.text: modelData.label
            }
        }
    }
}
