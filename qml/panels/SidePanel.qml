import QtQuick
import MyTradingView

// 右侧面板：自选与提醒两个页签。
Rectangle {
    id: side

    implicitWidth: 280
    color: Theme.panelBg

    property int activeTab: 0
    property string selectedSymbol: ""

    Column {
        anchors.fill: parent

        Row {
            width: parent.width
            height: 40

            Repeater {
                model: [qsTr("自选"), qsTr("提醒")]

                delegate: Rectangle {
                    width: side.width / 2
                    height: 40
                    color: "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        color: side.activeTab === index ? Theme.textPrimary : Theme.textSecondary
                        font.pixelSize: 12
                        font.bold: side.activeTab === index
                        font.family: Theme.fontFamily
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 2
                        color: side.activeTab === index ? Theme.accent : "transparent"
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: side.activeTab = index
                    }
                }
            }
        }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.border
        }

        WatchlistPanel {
            width: parent.width
            height: parent.height - 41
            visible: side.activeTab === 0
            selectedSymbol: side.selectedSymbol
            onSymbolActivated: (symbol) => side.symbolActivated(symbol)
        }

        AlertPanel {
            width: parent.width
            height: parent.height - 41
            visible: side.activeTab === 1
            currentSymbol: side.selectedSymbol
        }
    }

    signal symbolActivated(string symbol)
}
