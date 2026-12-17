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

    property int chartCount: uiSettings.chartCount
    // 每张图独立的标的与周期；工具栏作用于当前激活图。
    property var paneSymbols: [uiSettings.lastSymbol]
    property var paneIntervals: [uiSettings.lastInterval]
    property int activePane: 0

    onChartCountChanged: {
        uiSettings.chartCount = window.chartCount
        window.syncPaneCount()
    }

    Component.onCompleted: {
        window.paneSymbols = window.restoreList(uiSettings.paneSymbolsJson, [uiSettings.lastSymbol])
        window.paneIntervals = window.restoreList(uiSettings.paneIntervalsJson, [uiSettings.lastInterval])
        window.syncPaneCount()
    }

    onPaneSymbolsChanged: uiSettings.paneSymbolsJson = JSON.stringify(paneSymbols)
    onPaneIntervalsChanged: uiSettings.paneIntervalsJson = JSON.stringify(paneIntervals)

    Settings {
        id: uiSettings
        category: "ui"
        property string lastSymbol: "BTCUSDT"
        property string lastInterval: "1h"
        property int chartCount: 1
        property string paneSymbolsJson: ""
        property string paneIntervalsJson: ""
    }

    function restoreList(text, fallback) {
        try {
            const list = JSON.parse(text)
            if (Array.isArray(list) && list.length > 0)
                return list
        } catch (error) {
            console.warn("Main: 图表配置解析失败", error)
        }
        return fallback
    }

    function syncPaneCount() {
        const count = Math.max(1, window.chartCount)
        const symbols = window.paneSymbols.slice(0, count)
        const intervals = window.paneIntervals.slice(0, count)
        while (symbols.length < count)
            symbols.push(uiSettings.lastSymbol)
        while (intervals.length < count)
            intervals.push(uiSettings.lastInterval)
        window.paneSymbols = symbols
        window.paneIntervals = intervals
        if (window.activePane >= count)
            window.activePane = count - 1
    }

    function paneSymbol(index) {
        return window.paneSymbols[index] !== undefined ? window.paneSymbols[index]
                                                       : uiSettings.lastSymbol
    }

    function paneInterval(index) {
        return window.paneIntervals[index] !== undefined ? window.paneIntervals[index]
                                                         : uiSettings.lastInterval
    }

    function setPaneSymbol(index, symbol) {
        const value = symbol.trim().toUpperCase()
        if (!value)
            return
        const list = window.paneSymbols.slice()
        while (list.length <= index)
            list.push(uiSettings.lastSymbol)
        list[index] = value
        window.paneSymbols = list
        uiSettings.lastSymbol = value
    }

    function setPaneInterval(index, interval) {
        if (!interval)
            return
        const list = window.paneIntervals.slice()
        while (list.length <= index)
            list.push(uiSettings.lastInterval)
        list[index] = interval
        window.paneIntervals = list
        uiSettings.lastInterval = interval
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
            symbol: window.paneSymbol(window.activePane)
            interval: window.paneInterval(window.activePane)
            chartCount: window.chartCount

            onSymbolSubmitted: (symbol) => window.setPaneSymbol(window.activePane, symbol)
            onIntervalPicked: (interval) => window.setPaneInterval(window.activePane, interval)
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
                        symbol: window.paneSymbol(index)
                        interval: window.paneInterval(index)
                        chartId: "chart" + index
                        active: window.activePane === index
                        onActivated: window.activePane = index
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
                selectedSymbol: window.paneSymbol(window.activePane)
                onSymbolActivated: (symbol) => window.setPaneSymbol(window.activePane, symbol)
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
