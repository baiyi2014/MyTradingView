import QtQuick
import QtQuick.Layouts
import MyTradingView

// 底部状态栏：连接状态、数据量与更新时间，M2 起接入真实数据。
Rectangle {
    id: statusBar

    implicitHeight: 26
    color: Theme.panelBg

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: Theme.border
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 7
            Layout.preferredHeight: 7
            radius: 3.5
            color: MarketDataHub.online ? Theme.up : Theme.textSecondary
        }

        Text {
            text: MarketDataHub.online ? qsTr("已连接") : qsTr("未连接")
            color: Theme.textSecondary
            font.pixelSize: 11
            font.family: Theme.fontFamily
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.preferredHeight: 12
            color: Theme.border
        }

        Text {
            text: qsTr("K 线 %1").arg(MarketDataHub.barCount)
            color: Theme.textSecondary
            font.pixelSize: 11
            font.family: Theme.fontFamily
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.preferredHeight: 12
            color: Theme.border
        }

        Text {
            text: qsTr("延迟 —")
            color: Theme.textSecondary
            font.pixelSize: 11
            font.family: Theme.fontFamily
        }

        Item {
            Layout.fillWidth: true
        }

        Text {
            text: qsTr("最后更新 —")
            color: Theme.textSecondary
            font.pixelSize: 11
            font.family: Theme.fontFamily
        }
    }
}
