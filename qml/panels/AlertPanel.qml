import QtQuick
import MyTradingView

// 提醒面板：M0 空状态占位，M6 接入提醒规则管理。
Item {
    id: panel

    Column {
        anchors.centerIn: parent
        spacing: 10

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("暂无提醒")
            color: Theme.textPrimary
            font.pixelSize: 14
            font.family: Theme.fontFamily
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("价格与条件提醒将在 M6 阶段接入")
            color: Theme.textSecondary
            font.pixelSize: 11
            font.family: Theme.fontFamily
        }

        TvButton {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("新建提醒")
            enabled: false
            onClicked: {}
        }
    }
}
