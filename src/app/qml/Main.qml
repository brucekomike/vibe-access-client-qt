import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    width: 960
    height: 640
    visible: true
    title: app.brand.name
    color: app.brand.background

    header: TabBar {
        id: tabs
        visible: app.signedIn
        currentIndex: 0
        TabButton { text: qsTr("Products") }
        TabButton { text: qsTr("Settings") }
    }

    footer: Label {
        text: app.statusText
        color: app.brand.text
        elide: Text.ElideRight
        padding: 8
        width: window.width
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: app.signedIn ? tabs.currentIndex + 1 : 0

        SignInPage { }
        CatalogPage { }
        SettingsPage { }
    }
}
