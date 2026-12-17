import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtCore
import MyTradingView

ApplicationWindow {
    id: window

    width: initialWindowWidth
    height: initialWindowHeight
    minimumWidth: 900
    minimumHeight: 560
    visible: true
    title: qsTr("MyTradingView · 个人行情工作区")
    color: Theme.windowBg
    flags: Qt.Window | Qt.FramelessWindowHint

    property string currentSymbol: uiSettings.lastSymbol
    property string currentInterval: uiSettings.lastInterval
    property int chartCount: uiSettings.chartCount

    onCurrentSymbolChanged: uiSettings.lastSymbol = currentSymbol
    onCurrentIntervalChanged: uiSettings.lastInterval = currentInterval
    onChartCountChanged: uiSettings.chartCount = chartCount

    Settings {
        id: uiSettings
        category: "ui"
        property string lastSymbol: "BTCUSDT"
        property string lastInterval: "1h"
        property int chartCount: 1
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            title: window.title
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        TopToolbar {
            Layout.fillWidth: true
            symbol: window.currentSymbol
            interval: window.currentInterval
            chartCount: window.chartCount

            onSymbolSubmitted: (symbol) => window.currentSymbol = symbol
            onIntervalPicked: (interval) => window.currentInterval = interval
            onLayoutPicked: (count) => window.chartCount = count
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.border
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            DrawingToolbar {
                Layout.fillHeight: true
            }

            Rectangle {
                Layout.fillHeight: true
                width: 1
                color: Theme.border
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: window.chartCount === 1 ? 1 : 2
                columnSpacing: 1
                rowSpacing: 1

                Repeater {
                    model: window.chartCount

                    delegate: ChartPane {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        symbol: window.currentSymbol
                        interval: window.currentInterval
                        chartId: "chart" + index
                    }
                }
            }

            Rectangle {
                Layout.fillHeight: true
                width: 1
                color: Theme.border
            }

            SidePanel {
                Layout.fillHeight: true
                Layout.preferredWidth: 280
                selectedSymbol: window.currentSymbol
                onSymbolActivated: (symbol) => window.currentSymbol = symbol
            }
        }

        StatusBar {
            Layout.fillWidth: true
        }
    }

    Rectangle {
        id: alertToast

        property string message: ""

        visible: false
        z: 100
        anchors.top: parent.top
        anchors.topMargin: 90
        anchors.right: parent.right
        anchors.rightMargin: 300
        width: toastText.implicitWidth + 28
        height: 36
        radius: Theme.radius
        color: Theme.panelAltBg
        border.color: Theme.accent
        border.width: 1

        Text {
            id: toastText
            anchors.centerIn: parent
            text: alertToast.message
            color: Theme.textPrimary
            font.pixelSize: 12
            font.family: Theme.fontFamily
        }

        Timer {
            id: toastTimer
            interval: 6000
            onTriggered: alertToast.visible = false
        }
    }

    Connections {
        target: Alerts

        function onAlertTriggered(symbol, condition, price, lastPrice) {
            const direction = condition === "above" ? qsTr("上穿") : qsTr("下穿")
            alertToast.message = symbol + " " + direction + " " + Number(price).toFixed(2)
                                + qsTr("，现价 ") + Number(lastPrice).toFixed(2)
            alertToast.visible = true
            toastTimer.restart()
        }
    }

    // 无边框窗口的外描边，避免与桌面背景混在一起。
    Rectangle {
        anchors.fill: parent
        z: 999
        color: "transparent"
        border.width: 1
        border.color: Theme.border
    }

    WindowResizeArea {}
}
