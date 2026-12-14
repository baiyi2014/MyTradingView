import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MyTradingView

// 顶部工具栏：品种搜索、周期、图表类型、布局与设置入口。
Rectangle {
    id: toolbar

    implicitHeight: 48
    color: Theme.panelBg

    property string symbol: "BTCUSDT"
    property string interval: "1h"
    property int chartCount: 1

    signal symbolSubmitted(string symbol)
    signal intervalPicked(string interval)
    signal layoutPicked(int count)

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 8

        Text {
            text: "MyTradingView"
            color: Theme.accent
            font.pixelSize: 15
            font.bold: true
            font.family: Theme.fontFamily
        }

        Rectangle {
            Layout.preferredWidth: 200
            Layout.preferredHeight: 30
            Layout.alignment: Qt.AlignVCenter
            radius: Theme.radius
            color: Theme.panelAltBg
            border.color: Theme.border
            border.width: 1

            TextField {
                id: symbolField
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                text: toolbar.symbol
                placeholderText: qsTr("搜索品种，如 BTCUSDT")
                color: Theme.textPrimary
                placeholderTextColor: Theme.textSecondary
                font.pixelSize: 12
                font.family: Theme.fontFamily
                background: null
                selectByMouse: true
                onEditingFinished: toolbar.symbolSubmitted(text.trim().toUpperCase())
            }
        }

        Row {
            Layout.alignment: Qt.AlignVCenter
            spacing: 2

            Repeater {
                model: ["1m", "5m", "15m", "1h", "4h", "1D"]

                delegate: TvButton {
                    text: modelData
                    active: toolbar.interval === modelData
                    onClicked: toolbar.intervalPicked(modelData)
                }
            }
        }

        TvButton {
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("蜡烛图")
            onClicked: {}
        }

        TvButton {
            id: indicatorButton
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("指标")
            onClicked: indicatorDialog.open()
        }

        Item {
            Layout.fillWidth: true
        }

        TvButton {
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("1 图")
            active: toolbar.chartCount === 1
            onClicked: toolbar.layoutPicked(1)
        }

        TvButton {
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("2 图")
            active: toolbar.chartCount === 2
            onClicked: toolbar.layoutPicked(2)
        }

        TvButton {
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("4 图")
            active: toolbar.chartCount === 4
            onClicked: toolbar.layoutPicked(4)
        }

        TvButton {
            id: settingsButton
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("设置")
            onClicked: settingsPopup.open()
        }
    }

    SettingsPopup {
        id: settingsPopup
        x: Math.max(8, toolbar.width - width - 12)
        y: toolbar.height + 6
    }

    IndicatorDialog {
        id: indicatorDialog
        x: Math.max(8, Math.round((toolbar.width - width) / 2))
        y: toolbar.height + 6
    }
}
