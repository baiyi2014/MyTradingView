import QtQuick
import MyTradingView

// 轻量扁平按钮，统一工具栏与面板的操作样式。
Rectangle {
    id: control

    property string text: ""
    property bool active: false

    signal clicked()

    implicitWidth: Math.max(30, label.implicitWidth + 18)
    implicitHeight: 28
    radius: Theme.radius
    color: control.active
           ? Theme.accent
           : (hover.containsMouse ? Theme.panelAltBg : "transparent")
    border.width: control.active ? 0 : 1
    border.color: Theme.border
    opacity: enabled ? 1.0 : 0.45

    Text {
        id: label
        anchors.centerIn: parent
        text: control.text
        color: control.active ? "#ffffff" : Theme.textPrimary
        font.pixelSize: 12
        font.family: Theme.fontFamily
    }

    MouseArea {
        id: hover
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: control.clicked()
    }
}
