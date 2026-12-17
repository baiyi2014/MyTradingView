import QtQuick
import QtQuick.Controls
import MyTradingView

// 自选列表：实时报价、点击切换品种、右键增删排序、本地持久化。
Item {
    id: panel

    property string selectedSymbol: ""
    property bool adding: false
    property string hint: ""

    signal symbolActivated(string symbol)

    readonly property int priceWidth: 76
    readonly property int changeWidth: 62

    function fmtPrice(value) {
        if (value === undefined || value === null || value <= 0) return "—"
        if (value >= 1000) return value.toFixed(1)
        if (value >= 1) return value.toFixed(2)
        return value.toFixed(4)
    }

    function fmtChange(value) {
        if (value === undefined || value === null || value === 0) return "—"
        return (value > 0 ? "+" : "") + value.toFixed(2) + "%"
    }

    Column {
        anchors.fill: parent

        Row {
            width: parent.width - 24
            x: 12
            height: 30

            Text {
                width: parent.width - panel.priceWidth - panel.changeWidth - 26
                text: qsTr("品种")
                color: Theme.textSecondary
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }

            Text {
                width: panel.priceWidth
                horizontalAlignment: Text.AlignRight
                text: qsTr("最新价")
                color: Theme.textSecondary
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }

            Text {
                width: panel.changeWidth
                horizontalAlignment: Text.AlignRight
                text: qsTr("涨跌")
                color: Theme.textSecondary
                font.pixelSize: 11
                font.family: Theme.fontFamily
            }

            Item {
                width: 26
                height: parent.height

                Text {
                    anchors.centerIn: parent
                    text: panel.adding ? "×" : "＋"
                    color: addHover.containsMouse ? Theme.textPrimary : Theme.textSecondary
                    font.pixelSize: 16
                    font.family: Theme.fontFamily

                    MouseArea {
                        id: addHover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            panel.adding = !panel.adding
                            if (panel.adding) addField.forceActiveFocus()
                        }
                    }
                }
            }
        }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.border
        }

        TextField {
            id: addField
            visible: panel.adding
            width: parent.width - 24
            x: 12
            height: 30
            placeholderText: qsTr("输入品种代码，如 ETHUSDT")
            placeholderTextColor: Theme.textSecondary
            color: Theme.textPrimary
            font.pixelSize: 12
            font.family: Theme.fontFamily
            selectByMouse: true

            background: Rectangle {
                color: Theme.panelAltBg
                radius: Theme.radius
                border.color: Theme.border
                border.width: 1
            }

            onAccepted: {
                if (Watchlist.addSymbol(text)) {
                    text = ""
                    panel.adding = false
                }
            }
            Keys.onEscapePressed: {
                text = ""
                panel.adding = false
            }
        }

        Text {
            id: hintText
            visible: panel.hint !== ""
            width: parent.width - 24
            x: 12
            height: visible ? 20 : 0
            text: panel.hint
            color: Theme.down
            font.pixelSize: 11
            font.family: Theme.fontFamily
            elide: Text.ElideRight
        }

        Timer {
            id: hintTimer
            interval: 5000
            onTriggered: panel.hint = ""
        }

        Connections {
            target: Watchlist

            function onAddRejected(symbol) {
                panel.hint = symbol + qsTr(" 无行情，仅支持 Binance 现货交易对")
                hintTimer.restart()
            }
        }

        ListView {
            id: listView
            width: parent.width
            height: parent.height - 31 - (panel.adding ? 30 : 0) - (hintText.visible ? 20 : 0)
            clip: true
            model: Watchlist

            delegate: Rectangle {
                id: row
                width: listView.width
                height: 46
                color: model.symbol === panel.selectedSymbol
                       ? Theme.panelAltBg
                       : (rowArea.containsMouse ? Theme.panelAltBg : "transparent")

                Rectangle {
                    width: 2
                    height: parent.height
                    color: Theme.accent
                    visible: model.symbol === panel.selectedSymbol
                }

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
                        text: "Binance"
                        color: Theme.textSecondary
                        font.pixelSize: 10
                        font.family: Theme.fontFamily
                    }
                }

                Text {
                    width: panel.priceWidth
                    anchors.right: changeText.left
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignRight
                    text: model.invalid ? qsTr("无行情") : panel.fmtPrice(model.last)
                    color: model.invalid ? Theme.textSecondary : Theme.textPrimary
                    font.pixelSize: 12
                    font.family: Theme.fontFamily
                }

                Text {
                    id: changeText
                    width: panel.changeWidth
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignRight
                    text: panel.fmtChange(model.changePercent)
                    color: model.changePercent > 0 ? Theme.up
                           : (model.changePercent < 0 ? Theme.down : Theme.textSecondary)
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
                    id: rowArea
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: Qt.PointingHandCursor
                    onClicked: (mouse) => {
                        if (mouse.button === Qt.RightButton) {
                            rowMenu.popup(rowArea.mouseX, rowArea.mouseY)
                        } else {
                            panel.symbolActivated(model.symbol)
                        }
                    }
                }

                Menu {
                    id: rowMenu

                    MenuItem {
                        text: qsTr("上移")
                        onTriggered: Watchlist.moveUp(model.symbol)
                    }

                    MenuItem {
                        text: qsTr("下移")
                        onTriggered: Watchlist.moveDown(model.symbol)
                    }

                    MenuSeparator {}

                    MenuItem {
                        text: qsTr("删除")
                        onTriggered: Watchlist.removeSymbol(model.symbol)
                    }
                }
            }
        }
    }
}
