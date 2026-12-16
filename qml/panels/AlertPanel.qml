import QtQuick
import QtQuick.Controls
import MyTradingView

// 提醒面板：价格上穿/下穿规则，支持启用停用与删除。
Item {
    id: panel

    property string currentSymbol: ""

    function fmtPrice(value) {
        if (value === undefined || value === null || value <= 0) return "—"
        if (value >= 1000) return value.toFixed(1)
        if (value >= 1) return value.toFixed(2)
        return value.toFixed(4)
    }

    Column {
        id: form
        x: 12
        y: 10
        width: parent.width - 24
        spacing: 6

        TextField {
            id: symbolField
            width: parent.width
            height: 30
            text: panel.currentSymbol
            placeholderText: qsTr("品种，如 BTCUSDT")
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
        }

        Row {
            width: parent.width
            spacing: 6

            ComboBox {
                id: conditionBox
                width: parent.width - priceField.width - addButton.width - 12
                height: 30
                font.pixelSize: 12
                font.family: Theme.fontFamily
                model: [qsTr("上穿"), qsTr("下穿")]

                background: Rectangle {
                    color: Theme.panelAltBg
                    radius: Theme.radius
                    border.color: Theme.border
                    border.width: 1
                }

                contentItem: Text {
                    leftPadding: 8
                    rightPadding: 20
                    text: conditionBox.displayText
                    color: Theme.textPrimary
                    font: conditionBox.font
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                delegate: ItemDelegate {
                    width: conditionBox.width

                    contentItem: Text {
                        text: modelData
                        color: highlighted ? "#ffffff" : Theme.textPrimary
                        font.pixelSize: 12
                        font.family: Theme.fontFamily
                        verticalAlignment: Text.AlignVCenter
                    }

                    background: Rectangle {
                        color: highlighted ? Theme.accent : "transparent"
                    }
                }

                popup: Popup {
                    y: conditionBox.height + 2
                    width: conditionBox.width
                    padding: 2

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: conditionBox.popup.visible ? conditionBox.delegateModel : null
                        currentIndex: conditionBox.highlightedIndex
                    }

                    background: Rectangle {
                        color: Theme.panelAltBg
                        radius: Theme.radius
                        border.color: Theme.border
                        border.width: 1
                    }
                }
            }

            TextField {
                id: priceField
                width: 92
                height: 30
                placeholderText: qsTr("价格")
                placeholderTextColor: Theme.textSecondary
                color: Theme.textPrimary
                font.pixelSize: 12
                font.family: Theme.fontFamily
                selectByMouse: true
                validator: DoubleValidator { bottom: 0; decimals: 8 }

                background: Rectangle {
                    color: Theme.panelAltBg
                    radius: Theme.radius
                    border.color: Theme.border
                    border.width: 1
                }
            }

            TvButton {
                id: addButton
                width: 56
                text: qsTr("添加")
                onClicked: {
                    const price = Number(priceField.text)
                    if (symbolField.text.trim().length === 0 || !(price > 0)) {
                        hint.visible = true
                        return
                    }
                    const condition = conditionBox.currentIndex === 0 ? "above" : "below"
                    if (Alerts.addAlert(symbolField.text, condition, price)) {
                        hint.visible = false
                        priceField.text = ""
                    } else {
                        hint.visible = true
                    }
                }
            }
        }

        Text {
            id: hint
            visible: false
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("请输入有效的品种与价格，重复提醒不会添加")
            color: Theme.down
            font.pixelSize: 10
            font.family: Theme.fontFamily
        }
    }

    Rectangle {
        y: form.y + form.height + 8
        width: parent.width
        height: 1
        color: Theme.border
    }

    ListView {
        id: listView
        y: form.y + form.height + 9
        width: parent.width
        height: parent.height - y
        clip: true
        model: Alerts

        delegate: Rectangle {
            id: row
            width: listView.width
            height: 56
            color: rowArea.containsMouse ? Theme.panelAltBg : "transparent"

            Column {
                x: 12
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
                    text: model.enabled ? qsTr("监控中")
                          : (model.triggeredAt > 0 ? qsTr("已触发") : qsTr("已停用"))
                    color: model.enabled ? Theme.accent
                           : (model.triggeredAt > 0 ? Theme.down : Theme.textSecondary)
                    font.pixelSize: 10
                    font.family: Theme.fontFamily
                }
            }

            Column {
                anchors.right: actions.left
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Text {
                    anchors.right: parent.right
                    text: model.condition === "above" ? qsTr("上穿") : qsTr("下穿")
                    color: Theme.textSecondary
                    font.pixelSize: 10
                    font.family: Theme.fontFamily
                }

                Text {
                    anchors.right: parent.right
                    text: panel.fmtPrice(model.price)
                    color: Theme.textPrimary
                    font.pixelSize: 12
                    font.family: Theme.fontFamily
                }
            }

            Row {
                id: actions
                anchors.right: parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Text {
                    text: model.enabled ? qsTr("停用") : qsTr("启用")
                    color: Theme.textSecondary
                    font.pixelSize: 10
                    font.family: Theme.fontFamily

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Alerts.setEnabled(index, !model.enabled)
                    }
                }

                Text {
                    text: "×"
                    color: Theme.textSecondary
                    font.pixelSize: 14
                    font.family: Theme.fontFamily

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Alerts.removeAlert(index)
                    }
                }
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
                acceptedButtons: Qt.NoButton
            }
        }
    }

    Text {
        visible: Alerts.count === 0
        anchors.horizontalCenter: parent.horizontalCenter
        y: form.y + form.height + 40
        text: qsTr("暂无提醒，使用上方表单新建")
        color: Theme.textSecondary
        font.pixelSize: 11
        font.family: Theme.fontFamily
    }
}
