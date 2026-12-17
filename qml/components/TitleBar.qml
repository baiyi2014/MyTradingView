import QtQuick
import QtQuick.Layouts
import MyTradingView

// 自绘标题栏：无边框窗口的拖动、双击最大化与窗口控制按钮。
Rectangle {
    id: bar

    implicitHeight: 30
    color: Theme.panelBg

    property string title: ""

    readonly property var targetWindow: Window.window
    readonly property bool maximized: targetWindow !== null
                                      && targetWindow.visibility === Window.Maximized

    function toggleMaximize() {
        if (!targetWindow)
            return
        if (maximized)
            targetWindow.showNormal()
        else
            targetWindow.showMaximized()
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Row {
            Layout.alignment: Qt.AlignVCenter
            Layout.leftMargin: 12
            spacing: 8

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 8
                height: 8
                radius: 4
                color: Theme.accent
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: bar.title
                color: Theme.textSecondary
                font.pixelSize: 12
                font.family: Theme.fontFamily
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            MouseArea {
                anchors.fill: parent

                property real pressX: 0
                property real pressY: 0
                property bool dragging: false

                onPressed: (mouse) => {
                    pressX = mouse.x
                    pressY = mouse.y
                    dragging = false
                }
                onPositionChanged: (mouse) => {
                    if (dragging || !(mouse.buttons & Qt.LeftButton))
                        return
                    if (Math.abs(mouse.x - pressX) + Math.abs(mouse.y - pressY) < 4)
                        return
                    dragging = true
                    if (bar.targetWindow)
                        bar.targetWindow.startSystemMove()
                }
                onDoubleClicked: bar.toggleMaximize()
            }
        }

        WindowButton {
            kind: "min"
            onClicked: {
                if (bar.targetWindow)
                    bar.targetWindow.showMinimized()
            }
        }

        WindowButton {
            kind: bar.maximized ? "restore" : "max"
            onClicked: bar.toggleMaximize()
        }

        WindowButton {
            kind: "close"
            onClicked: {
                if (bar.targetWindow)
                    bar.targetWindow.close()
            }
        }
    }
}
