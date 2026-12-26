import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    readonly property bool isDark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark
    readonly property color bgColor: isDark ? "#18181B" : app.brand.background
    readonly property color surfaceColor: isDark ? "#232327" : app.brand.surface
    readonly property color cardColor: isDark ? "#252529" : "#FFFFFF"
    readonly property color fgColor: isDark ? "#F4F4F6" : app.brand.text
    readonly property color mutedFgColor: isDark ? Qt.rgba(0.96, 0.96, 0.97, 0.62) : Qt.rgba(0.11, 0.11, 0.12, 0.62)
    readonly property color fgColorOnPrimary: app.brand.textOnPrimary || "#FFFFFF"
    readonly property color borderColor: isDark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(0, 0, 0, 0.08)
    readonly property color subtleBgColor: isDark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0, 0, 0, 0.045)
    readonly property color hoverBgColor: isDark ? Qt.rgba(1, 1, 1, 0.11) : Qt.rgba(0, 0, 0, 0.08)
    readonly property color footerBgColor: isDark ? "#151518" : app.brand.surface
    readonly property int radiusCard: 14
    readonly property int radiusDialog: 16
    readonly property int radiusControl: 10
    readonly property int radiusPill: 999
    readonly property bool showCatalog: app.signedIn || !app.requiresAuth

    width: 960
    height: 640
    minimumWidth: 720
    minimumHeight: 480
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
        width: Math.min(window.width - 64, 460)
        padding: 20
        property string messageText: ""
        property string fallbackUrl: ""

        background: Rectangle {
            color: window.cardColor
            radius: window.radiusDialog
            border.color: window.borderColor
            border.width: 1
        }

        header: Label {
            topPadding: 20
            leftPadding: 22
            rightPadding: 22
            bottomPadding: 4
            text: i18n.strings.dlgErrorTitle
            font.pixelSize: 17
            font.weight: Font.DemiBold
            color: window.fgColor
        }

        contentItem: Label {
            text: errorDialog.messageText
            color: window.mutedFgColor
            font.pixelSize: 14
            lineHeight: 1.35
            wrapMode: Text.WordWrap
        }

        footer: Rectangle {
            color: "transparent"
            implicitHeight: errFooterRow.implicitHeight + 28

            RowLayout {
                id: errFooterRow
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                anchors.bottomMargin: 16
                spacing: 10

                Item { Layout.fillWidth: true }

                Button {
                    visible: errorDialog.fallbackUrl.length > 0
                    text: i18n.strings.btnOpenInBrowser
                    hoverEnabled: true
                    onClicked: {
                        app.openUrlInBrowser(errorDialog.fallbackUrl)
                        errorDialog.close()
                    }
                    background: Rectangle {
                        radius: window.radiusControl
                        color: parent.hovered ? window.hoverBgColor : window.subtleBgColor
                    }
                    contentItem: Text {
                        text: parent.text
                        color: window.fgColor
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 14
                        rightPadding: 14
                    }
                }

                Button {
                    text: i18n.strings.btnClose
                    hoverEnabled: true
                    onClicked: errorDialog.close()
                    background: Rectangle {
                        radius: window.radiusControl
                        color: app.brand.primary
                        opacity: parent.down ? 0.82 : (parent.hovered ? 0.92 : 1.0)
                    }
                    contentItem: Text {
                        text: parent.text
                        color: window.fgColorOnPrimary
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 16
                        rightPadding: 16
                    }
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
        implicitHeight: 54
        background: Rectangle {
            color: window.surfaceColor
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: window.borderColor
            }
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            spacing: 10

            TabBar {
                id: tabs
                currentIndex: 0
                spacing: 4
                background: Rectangle {
                    radius: window.radiusControl
                    color: window.subtleBgColor
                }

                Repeater {
                    model: [i18n.strings.tabProducts, i18n.strings.tabSettings]
                    TabButton {
                        required property string modelData
                        required property int index
                        text: modelData
                        width: implicitWidth + 24
                        implicitHeight: 34
                        hoverEnabled: true
                        background: Rectangle {
                            anchors.fill: parent
                            anchors.margins: 3
                            radius: window.radiusControl - 2
                            color: tabs.currentIndex === index ? window.cardColor : (parent.hovered ? window.hoverBgColor : "transparent")
                            border.color: tabs.currentIndex === index ? window.borderColor : "transparent"
                            border.width: 1
                        }
                        contentItem: Text {
                            text: parent.text
                            color: tabs.currentIndex === index ? window.fgColor : window.mutedFgColor
                            font.pixelSize: 13
                            font.weight: tabs.currentIndex === index ? Font.DemiBold : Font.Normal
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Button {
                text: i18n.strings.btnRefresh
                enabled: !app.busy
                hoverEnabled: true
                implicitHeight: 32
                onClicked: app.refresh()
                background: Rectangle {
                    radius: window.radiusControl
                    color: parent.down ? window.hoverBgColor : (parent.hovered ? window.hoverBgColor : window.subtleBgColor)
                    opacity: parent.enabled ? 1.0 : 0.45
                }
                contentItem: Text {
                    text: parent.text
                    color: window.fgColor
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                    rightPadding: 12
                }
            }

            Button {
                text: i18n.strings.btnDownloadOptions
                hoverEnabled: true
                implicitHeight: 32
                onClicked: downloadOptionsDialog.open()
                background: Rectangle {
                    radius: window.radiusControl
                    color: parent.down ? window.hoverBgColor : (parent.hovered ? window.hoverBgColor : window.subtleBgColor)
                }
                contentItem: Text {
                    text: parent.text
                    color: window.fgColor
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                    rightPadding: 12
                }
            }

            Rectangle {
                radius: window.radiusPill
                color: window.subtleBgColor
                implicitHeight: langRow.implicitHeight + 4
                implicitWidth: langRow.implicitWidth + 4

                RowLayout {
                    id: langRow
                    anchors.centerIn: parent
                    spacing: 2

                    Button {
                        text: i18n.strings.langEn
                        implicitHeight: 26
                        hoverEnabled: true
                        onClicked: i18n.setLanguage("en")
                        background: Rectangle {
                            radius: window.radiusPill
                            color: !i18n.isChinese ? app.brand.primary : (parent.hovered ? window.hoverBgColor : "transparent")
                        }
                        contentItem: Text {
                            text: parent.text
                            color: !i18n.isChinese ? window.fgColorOnPrimary : window.mutedFgColor
                            font.pixelSize: 12
                            font.weight: !i18n.isChinese ? Font.DemiBold : Font.Normal
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 10
                            rightPadding: 10
                        }
                    }

                    Button {
                        text: i18n.strings.langZh
                        implicitHeight: 26
                        hoverEnabled: true
                        onClicked: i18n.setLanguage("zh-CN")
                        background: Rectangle {
                            radius: window.radiusPill
                            color: i18n.isChinese ? app.brand.primary : (parent.hovered ? window.hoverBgColor : "transparent")
                        }
                        contentItem: Text {
                            text: parent.text
                            color: i18n.isChinese ? window.fgColorOnPrimary : window.mutedFgColor
                            font.pixelSize: 12
                            font.weight: i18n.isChinese ? Font.DemiBold : Font.Normal
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 10
                            rightPadding: 10
                        }
                    }
                }
            }
        }
    }

    footer: Rectangle {
        color: window.footerBgColor
        implicitHeight: statusLabel.implicitHeight + 4
        width: window.width

        Rectangle {
            anchors.top: parent.top
            width: parent.width
            height: 1
            color: window.borderColor
        }

        Label {
            id: statusLabel
            anchors.fill: parent
            text: app.statusText
            color: window.mutedFgColor
            font.pixelSize: 12
            elide: Text.ElideRight
            leftPadding: 16
            rightPadding: 16
            topPadding: 8
            bottomPadding: 8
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
