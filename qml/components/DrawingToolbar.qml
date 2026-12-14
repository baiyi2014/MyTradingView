import QtQuick
import QtQuick.Controls
import MyTradingView

// 左侧绘图工具栏，M0 仅提供工具选择与高亮，M4 接入绘图逻辑。
Rectangle {
    id: bar

    implicitWidth: 44
    color: Theme.panelBg

    property string currentTool: "cursor"

    readonly property var tools: [
        { id: "cursor", glyph: "↖", label: qsTr("光标") },
        { id: "trendline", glyph: "／", label: qsTr("趋势线") },
        { id: "hline", glyph: "─", label: qsTr("水平线") },
        { id: "vline", glyph: "│", label: qsTr("垂直线") },
        { id: "rectangle", glyph: "▭", label: qsTr("矩形") },
        { id: "channel", glyph: "∥", label: qsTr("平行通道") },
        { id: "fib", glyph: "F", label: qsTr("斐波那契回撤") },
        { id: "text", glyph: "T", label: qsTr("文本") },
        { id: "measure", glyph: "↔", label: qsTr("测量") }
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
                color: bar.currentTool === modelData.id
                       ? Theme.accent
                       : (toolHover.containsMouse ? Theme.panelAltBg : "transparent")

                Text {
                    anchors.centerIn: parent
                    text: modelData.glyph
                    color: bar.currentTool === modelData.id ? "#ffffff" : Theme.textPrimary
                    font.pixelSize: 14
                    font.family: Theme.fontFamily
                }

                MouseArea {
                    id: toolHover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: bar.currentTool = modelData.id
                }

                ToolTip.visible: toolHover.containsMouse
                ToolTip.delay: 500
                ToolTip.text: modelData.label
            }
        }
    }
}
