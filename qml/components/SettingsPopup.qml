import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MyTradingView

// 界面设置：主题与语言。
Popup {
    id: popup

    width: 260
    padding: 14
    modal: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        color: Theme.panelBg
        radius: Theme.radius
        border.color: Theme.border
        border.width: 1
    }

    ColumnLayout {
        width: parent.width
        spacing: 10

        Text {
            text: qsTr("界面设置")
            color: Theme.textPrimary
            font.pixelSize: 13
            font.bold: true
            font.family: Theme.fontFamily
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        RowLayout {
            Layout.fillWidth: true

            Text {
                text: qsTr("深色主题")
                color: Theme.textSecondary
                font.pixelSize: 12
                font.family: Theme.fontFamily
                Layout.fillWidth: true
            }

            Switch {
                id: themeSwitch
                checked: Theme.dark
                onToggled: Theme.dark = checked

                indicator: Rectangle {
                    implicitWidth: 40
                    implicitHeight: 20
                    radius: 10
                    x: themeSwitch.leftPadding
                    y: parent.height / 2 - height / 2
                    color: themeSwitch.checked ? Theme.accent : Theme.border

                    Rectangle {
                        x: themeSwitch.checked ? parent.width - width - 2 : 2
                        y: 2
                        width: 16
                        height: 16
                        radius: 8
                        color: "#ffffff"

                        Behavior on x {
                            NumberAnimation { duration: 120 }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Text {
                text: qsTr("图表联动")
                color: Theme.textSecondary
                font.pixelSize: 12
                font.family: Theme.fontFamily
                Layout.fillWidth: true
            }

            Switch {
                id: linkSwitch
                checked: ChartLink.syncEnabled
                onToggled: ChartLink.syncEnabled = checked

                indicator: Rectangle {
                    implicitWidth: 40
                    implicitHeight: 20
                    radius: 10
                    x: linkSwitch.leftPadding
                    y: parent.height / 2 - height / 2
                    color: linkSwitch.checked ? Theme.accent : Theme.border

                    Rectangle {
                        x: linkSwitch.checked ? parent.width - width - 2 : 2
                        y: 2
                        width: 16
                        height: 16
                        radius: 8
                        color: "#ffffff"

                        Behavior on x {
                            NumberAnimation { duration: 120 }
                        }
                    }
                }
            }
        }

        Text {
            text: qsTr("语言 / Language")
            color: Theme.textSecondary
            font.pixelSize: 12
            font.family: Theme.fontFamily
        }

        ComboBox {
            id: languageBox
            Layout.fillWidth: true
            implicitHeight: 30
            model: [qsTr("跟随系统"), qsTr("简体中文"), "English"]
            font.pixelSize: 12
            font.family: Theme.fontFamily

            currentIndex: {
                const keys = ["system", "zh_CN", "en_US"]
                const index = keys.indexOf(LanguageManager.language)
                return index < 0 ? 0 : index
            }

            onActivated: {
                const keys = ["system", "zh_CN", "en_US"]
                LanguageManager.language = keys[index]
            }

            background: Rectangle {
                color: Theme.panelAltBg
                radius: Theme.radius
                border.color: Theme.border
                border.width: 1
            }

            contentItem: Text {
                leftPadding: 10
                rightPadding: 24
                text: languageBox.displayText
                color: Theme.textPrimary
                font: languageBox.font
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }

            delegate: ItemDelegate {
                width: languageBox.width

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
                y: languageBox.height + 2
                width: languageBox.width
                padding: 2

                contentItem: ListView {
                    clip: true
                    implicitHeight: contentHeight
                    model: languageBox.popup.visible ? languageBox.delegateModel : null
                    currentIndex: languageBox.highlightedIndex
                }

                background: Rectangle {
                    color: Theme.panelAltBg
                    radius: Theme.radius
                    border.color: Theme.border
                    border.width: 1
                }
            }
        }
    }
}
