import QtQuick

// 无边框窗口的 8 向拖拽边缘：交给系统处理缩放，最大化/全屏时自动失效。
Item {
    id: root

    anchors.fill: parent
    z: 1000

    readonly property int thickness: 5
    readonly property var targetWindow: Window.window
    readonly property bool resizeDisabled: targetWindow === null
                                           || targetWindow.visibility === Window.Maximized
                                           || targetWindow.visibility === Window.FullScreen

    function beginResize(edges) {
        if (targetWindow && !resizeDisabled)
            targetWindow.startSystemResize(edges)
    }

    // 四边
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: root.thickness
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeVerCursor
        onPressed: root.beginResize(Qt.TopEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.thickness
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeVerCursor
        onPressed: root.beginResize(Qt.BottomEdge)
    }

    MouseArea {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        width: root.thickness
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeHorCursor
        onPressed: root.beginResize(Qt.LeftEdge)
    }

    MouseArea {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: root.thickness
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeHorCursor
        onPressed: root.beginResize(Qt.RightEdge)
    }

    // 四角（后声明以覆盖边）
    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        width: root.thickness + 1
        height: root.thickness + 1
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeFDiagCursor
        onPressed: root.beginResize(Qt.TopEdge | Qt.LeftEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        width: root.thickness + 1
        height: root.thickness + 1
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeBDiagCursor
        onPressed: root.beginResize(Qt.TopEdge | Qt.RightEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        width: root.thickness + 1
        height: root.thickness + 1
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeBDiagCursor
        onPressed: root.beginResize(Qt.BottomEdge | Qt.LeftEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: root.thickness + 1
        height: root.thickness + 1
        enabled: !root.resizeDisabled
        cursorShape: Qt.SizeFDiagCursor
        onPressed: root.beginResize(Qt.BottomEdge | Qt.RightEdge)
    }
}
