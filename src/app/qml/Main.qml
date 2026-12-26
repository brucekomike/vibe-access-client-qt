import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    readonly property bool isDark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark
    readonly property color bgColor: isDark ? "#1C1C1E" : app.brand.background
    readonly property color surfaceColor: isDark ? "#2C2C2E" : app.brand.surface
    readonly property color fgColor: isDark ? "#F5F5F7" : app.brand.text
    readonly property color fgColorOnPrimary: app.brand.textOnPrimary || "#FFFFFF"
    readonly property color footerBgColor: isDark ? "#141416" : app.brand.surface
    readonly property bool showCatalog: app.signedIn || !app.requiresAuth

    width: 960
    height: 640
    visible: true
    title: app.brand.name
    color: window.bgColor

    DownloadOptionsDialog {
        id: downloadOptionsDialog
    }

    Dialog {
        id: errorDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(window.width - 64, 480)
        property string messageText: ""
        property string fallbackUrl: ""

        background: Rectangle {
            color: window.surfaceColor
            radius: 10
            border.color: window.isDark ? "#48484A" : "#D1D1D6"
            border.width: 1
        }

        header: Label {
            padding: 16
            text: i18n.strings.dlgErrorTitle
            font.pixelSize: 16
            font.bold: true
            color: window.fgColor
        }

        contentItem: Label {
            text: errorDialog.messageText
            color: window.fgColor
            wrapMode: Text.WordWrap
        }

        footer: Rectangle {
            color: "transparent"
            implicitHeight: errFooterRow.implicitHeight + 24

            RowLayout {
                id: errFooterRow
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Item { Layout.fillWidth: true }

                Button {
                    visible: errorDialog.fallbackUrl.length > 0
                    text: i18n.strings.btnOpenInBrowser
                    onClicked: {
                        app.openUrlInBrowser(errorDialog.fallbackUrl)
                        errorDialog.close()
                    }
                }

                Button {
                    text: i18n.strings.btnClose
                    onClicked: errorDialog.close()
                }
            }
        }
    }

    Connections {
        target: app
        function onErrorOccurred(message, fallbackUrl) {
            errorDialog.messageText = message
            errorDialog.fallbackUrl = fallbackUrl
            errorDialog.open()
        }
    }

    header: ToolBar {
        visible: window.showCatalog
        background: Rectangle {
            color: window.surfaceColor
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: window.isDark ? "#3A3A3C" : "#E5E5EA"
            }
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            spacing: 8

            TabBar {
                id: tabs
                currentIndex: 0
                background: Item {}
                TabButton { text: i18n.strings.tabProducts; width: implicitWidth + 16 }
                TabButton { text: i18n.strings.tabSettings; width: implicitWidth + 16 }
            }

            Item { Layout.fillWidth: true }

            Button {
                text: i18n.strings.btnRefresh
                enabled: !app.busy
                onClicked: app.refresh()
            }

            Button {
                text: i18n.strings.btnDownloadOptions
                onClicked: downloadOptionsDialog.open()
            }

            RowLayout {
                spacing: 2
                Button {
                    text: i18n.strings.langEn
                    onClicked: i18n.setLanguage("en")
                    background: Rectangle {
                        radius: 4
                        color: !i18n.isChinese ? app.brand.primary : "transparent"
                        border.color: window.isDark ? "#5A5A5E" : "#C7C7CC"
                        border.width: !i18n.isChinese ? 0 : 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: !i18n.isChinese ? window.fgColorOnPrimary : window.fgColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                        rightPadding: 8
                    }
                }
                Button {
                    text: i18n.strings.langZh
                    onClicked: i18n.setLanguage("zh-CN")
                    background: Rectangle {
                        radius: 4
                        color: i18n.isChinese ? app.brand.primary : "transparent"
                        border.color: window.isDark ? "#5A5A5E" : "#C7C7CC"
                        border.width: i18n.isChinese ? 0 : 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: i18n.isChinese ? window.fgColorOnPrimary : window.fgColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                        rightPadding: 8
                    }
                }
            }
        }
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
