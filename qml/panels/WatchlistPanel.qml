import QtQuick
import MyTradingView

// 自选列表：M0 使用占位数据，M5 接入真实行情。
Item {
    id: panel

    signal symbolActivated(string symbol)

    ListModel {
        id: sampleModel
        ListElement { symbol: "BTCUSDT"; source: "Binance"; price: "—"; change: "—" }
        ListElement { symbol: "ETHUSDT"; source: "Binance"; price: "—"; change: "—" }
        ListElement { symbol: "SOLUSDT"; source: "Binance"; price: "—"; change: "—" }
        ListElement { symbol: "BNBUSDT"; source: "Binance"; price: "—"; change: "—" }
        ListElement { symbol: "XRPUSDT"; source: "Binance"; price: "—"; change: "—" }
    }

    Column {
        anchors.fill: parent

        Row {
            width: parent.width - 24
            x: 12
            height: 30

            Text {
                width: parent.width - 150
                text: qsTr("品种")
                color: Theme.textSecondary
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }

            Text {
                width: 80
                horizontalAlignment: Text.AlignRight
                text: qsTr("最新价")
                color: Theme.textSecondary
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }

            Text {
                width: 70
                horizontalAlignment: Text.AlignRight
                text: qsTr("涨跌")
                color: Theme.textSecondary
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }
        }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.border
        }

        ListView {
            id: listView
            width: parent.width
            height: parent.height - 31
            clip: true
            model: sampleModel

            delegate: Rectangle {
                width: listView.width
                height: 46
                color: rowHover.containsMouse ? Theme.panelAltBg : "transparent"

                Column {
                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Text {
                        text: model.symbol
                        color: Theme.textPrimary
                        font.pixelSize: 12
                        font.bold: true
                        font.family: Theme.fontFamily
                    }

                    Text {
                        text: model.source
                        color: Theme.textSecondary
                        font.pixelSize: 10
                        font.family: Theme.fontFamily
                    }
                }

                Text {
                    width: 80
                    anchors.right: changeText.left
                    anchors.rightMargin: 0
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignRight
                    text: model.price
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    font.family: Theme.fontFamily
                }

                Text {
                    id: changeText
                    width: 70
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignRight
                    text: model.change
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    font.family: Theme.fontFamily
                }

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: Theme.border
                    opacity: 0.5
                }

                MouseArea {
                    id: rowHover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: panel.symbolActivated(model.symbol)
                }
            }
        }
    }

    Text {
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        anchors.horizontalCenter: parent.horizontalCenter
        text: qsTr("行情接入将在 M5 阶段完成")
        color: Theme.textSecondary
        font.pixelSize: 10
        font.family: Theme.fontFamily
    }
}
