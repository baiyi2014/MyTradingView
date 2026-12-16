pragma Singleton
import QtQuick
import QtCore

// 全局主题：颜色与尺寸集中管理，禁止在组件内散落硬编码色值。
QtObject {
    id: theme

    property Settings store: Settings {
        category: "ui"
        property bool dark: true
    }

    property bool dark: store.dark

    onDarkChanged: store.dark = dark

    readonly property color windowBg: dark ? "#0d1117" : "#eef1f6"
    readonly property color panelBg: dark ? "#161b24" : "#ffffff"
    readonly property color panelAltBg: dark ? "#1b2230" : "#f5f7fb"
    readonly property color border: dark ? "#232a38" : "#d8dee9"
    readonly property color textPrimary: dark ? "#e6e9ef" : "#1b2330"
    readonly property color textSecondary: dark ? "#8b94a7" : "#5c6675"

    readonly property color accent: "#2962ff"
    readonly property color up: "#26a69a"
    readonly property color down: "#ef5350"
    readonly property color grid: dark ? "#1e2531" : "#e4e8f0"

    readonly property int radius: 6
    readonly property int spacing: 8
    readonly property string fontFamily: "Microsoft YaHei UI"
}
