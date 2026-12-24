import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    readonly property bool isDark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark
    readonly property color bgColor: isDark ? "#1C1C1E" : app.brand.background
    readonly property color surfaceColor: isDark ? "#2C2C2E" : app.brand.surface
    readonly property color fgColor: isDark ? "#F5F5F7" : app.brand.text
    readonly property color footerBgColor: isDark ? "#141416" : app.brand.surface
    readonly property bool showCatalog: app.signedIn || !app.requiresAuth

    width: 960
    height: 640
    visible: true
    title: app.brand.name
    color: window.bgColor

    header: TabBar {
        id: tabs
        visible: window.showCatalog
        currentIndex: 0
        TabButton { text: qsTr("Products") }
        TabButton { text: qsTr("Settings") }
    }

    footer: Rectangle {
        color: window.footerBgColor
        implicitHeight: statusLabel.implicitHeight
        width: window.width

        Label {
            id: statusLabel
            anchors.fill: parent
            text: app.statusText
            color: window.fgColor
            elide: Text.ElideRight
            padding: 8
        }
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: window.showCatalog ? tabs.currentIndex + 1 : 0

        SignInPage { }
        CatalogPage { }
        SettingsPage { }
    }
}
