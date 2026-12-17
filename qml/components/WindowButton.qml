import QtQuick
import MyTradingView

// 窗口控制按钮：最小化 / 最大化（还原）/ 关闭，图标用矢量绘制保证清晰度。
Rectangle {
    id: button

    property string kind: "min"

    signal clicked()

    implicitWidth: 46
    implicitHeight: 30
    color: hover.containsMouse ? (button.kind === "close" ? Theme.down : Theme.panelAltBg)
                               : "transparent"

    readonly property color iconColor: hover.containsMouse && button.kind === "close"
                                       ? "#ffffff" : Theme.textSecondary

    // 最小化：一条横线
    Rectangle {
        visible: button.kind === "min"
        anchors.centerIn: parent
        width: 10
        height: 1
        color: button.iconColor
    }

    // 最大化：空心方框
    Rectangle {
        visible: button.kind === "max"
        anchors.centerIn: parent
        width: 10
        height: 10
        color: "transparent"
        border.width: 1
        border.color: button.iconColor
    }

    // 还原：两个错位方框
    Item {
        visible: button.kind === "restore"
        anchors.centerIn: parent
        width: 12
        height: 12

        Rectangle {
            x: 2
            y: 0
            width: 8
            height: 8
            color: "transparent"
            border.width: 1
            border.color: button.iconColor
        }

        Rectangle {
            x: 0
            y: 4
            width: 8
            height: 8
            color: button.color
            border.width: 1
            border.color: button.iconColor
        }
    }

    // 关闭：两条交叉斜线
    Item {
        visible: button.kind === "close"
        anchors.centerIn: parent
        width: 12
        height: 12

        Rectangle {
            anchors.centerIn: parent
            width: 11
            height: 1
            color: button.iconColor
            rotation: 45
        }

        Rectangle {
            anchors.centerIn: parent
            width: 11
            height: 1
            color: button.iconColor
            rotation: -45
        }
    }

    MouseArea {
        id: hover
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: button.clicked()
    }
}
