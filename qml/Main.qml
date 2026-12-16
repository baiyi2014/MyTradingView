import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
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

    property string currentSymbol: "BTCUSDT"
    property string currentInterval: "1h"
    property int chartCount: 1

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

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
}
