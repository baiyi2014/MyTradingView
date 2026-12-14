import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MyTradingView

// 指标设置：主图叠加开关与参数、副图指标选择。
Popup {
    id: dialog

    width: 330
    padding: 14
    modal: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    readonly property var lengthOptions: [5, 10, 20, 50, 100, 200]
    readonly property var overlayDefs: [
        { id: "ma", label: "MA", params: ({ length: 20 }), mult: false },
        { id: "ema", label: "EMA", params: ({ length: 50 }), mult: false },
        { id: "boll", label: "BOLL", params: ({ length: 20, mult: 2 }), mult: true }
    ]
    readonly property var subDefs: [
        { id: "", label: qsTr("无") },
        { id: "vol", label: "VOL" },
        { id: "macd", label: "MACD" },
        { id: "rsi", label: "RSI" },
        { id: "kdj", label: "KDJ" }
    ]

    function findOverlay(id) {
        const list = ChartSettings.overlays
        for (let i = 0; i < list.length; ++i) {
            if (list[i].id === id)
                return list[i]
        }
        return null
    }

    function overlayEnabled(id) {
        return findOverlay(id) !== null
    }

    function overlayParam(id, key, fallback) {
        const item = findOverlay(id)
        if (item && item.params && item.params[key] !== undefined)
            return item.params[key]
        return fallback
    }

    function toggleOverlay(id, defaults) {
        const list = ChartSettings.overlays
        const next = []
        let found = false
        for (let i = 0; i < list.length; ++i) {
            if (list[i].id === id) {
                found = true
                continue
            }
            next.push({ id: list[i].id, params: Object.assign({}, list[i].params) })
        }
        if (!found)
            next.push({ id: id, params: Object.assign({}, defaults) })
        ChartSettings.overlays = next
    }

    function setOverlayParam(id, key, value) {
        const list = ChartSettings.overlays
        const next = []
        for (let i = 0; i < list.length; ++i) {
            const item = list[i]
            const params = Object.assign({}, item.params)
            if (item.id === id)
                params[key] = value
            next.push({ id: item.id, params: params })
        }
        ChartSettings.overlays = next
    }

    component ParamBox: ComboBox {
        id: box
        implicitHeight: 26
        font.pixelSize: 11
        font.family: Theme.fontFamily

        background: Rectangle {
            color: Theme.panelAltBg
            radius: Theme.radius
            border.color: Theme.border
            border.width: 1
        }

        contentItem: Text {
            leftPadding: 8
            rightPadding: 20
            text: box.displayText
            color: Theme.textPrimary
            font: box.font
            verticalAlignment: Text.AlignVCenter
        }

        delegate: ItemDelegate {
            width: box.width

            contentItem: Text {
                text: modelData
                color: highlighted ? "#ffffff" : Theme.textPrimary
                font.pixelSize: 11
                font.family: Theme.fontFamily
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                color: highlighted ? Theme.accent : "transparent"
            }
        }

        popup: Popup {
            y: box.height + 2
            width: box.width
            padding: 2

            contentItem: ListView {
                clip: true
                implicitHeight: contentHeight
                model: box.popup.visible ? box.delegateModel : null
                currentIndex: box.highlightedIndex
            }

            background: Rectangle {
                color: Theme.panelAltBg
                radius: Theme.radius
                border.color: Theme.border
                border.width: 1
            }
        }
    }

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
            text: qsTr("指标设置")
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

        Text {
            text: qsTr("主图叠加")
            color: Theme.textSecondary
            font.pixelSize: 12
            font.family: Theme.fontFamily
        }

        Repeater {
            model: dialog.overlayDefs

            delegate: RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TvButton {
                    text: modelData.label
                    active: dialog.overlayEnabled(modelData.id)
                    onClicked: dialog.toggleOverlay(modelData.id, modelData.params)
                }

                Item {
                    Layout.fillWidth: true
                }

                ParamBox {
                    visible: dialog.overlayEnabled(modelData.id)
                    Layout.preferredWidth: 76
                    model: dialog.lengthOptions
                    currentIndex: {
                        const length = dialog.overlayParam(modelData.id, "length", 20)
                        const index = dialog.lengthOptions.indexOf(length)
                        return index < 0 ? 2 : index
                    }
                    onActivated: dialog.setOverlayParam(modelData.id, "length", dialog.lengthOptions[index])
                }

                ParamBox {
                    visible: modelData.mult && dialog.overlayEnabled(modelData.id)
                    Layout.preferredWidth: 60
                    model: [1, 2, 3]
                    currentIndex: dialog.overlayParam(modelData.id, "mult", 2) - 1
                    onActivated: dialog.setOverlayParam(modelData.id, "mult", index + 1)
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        Text {
            text: qsTr("副图")
            color: Theme.textSecondary
            font.pixelSize: 12
            font.family: Theme.fontFamily
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Repeater {
                model: dialog.subDefs

                delegate: TvButton {
                    text: modelData.label
                    active: ChartSettings.subIndicator === modelData.id
                    onClicked: ChartSettings.subIndicator = modelData.id
                }
            }
        }
    }
}
