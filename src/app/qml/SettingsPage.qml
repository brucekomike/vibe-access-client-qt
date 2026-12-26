import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: window.bgColor }

    function mirrorDisplayName(mode) {
        if (mode === "ghproxy.net") return i18n.strings.mirrorGhProxyNet
        if (mode === "gh-proxy.com") return i18n.strings.mirrorGhProxyCom
        if (mode === "custom") return i18n.strings.mirrorCustom
        return i18n.strings.mirrorDirect
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.min(parent.width, 720)
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 14

            Item { Layout.preferredHeight: 10 }

            Label {
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                text: i18n.strings.settingsTitle
                font.pixelSize: 22
                font.weight: Font.DemiBold
                color: window.fgColor
            }

            // Language card
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                radius: window.radiusCard
                color: window.cardColor
                border.color: window.borderColor
                border.width: 1
                implicitHeight: langCardRow.implicitHeight + 32

                RowLayout {
                    id: langCardRow
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    Label {
                        text: i18n.strings.labelLanguage
                        color: window.fgColor
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }

                    Item { Layout.fillWidth: true }

                    Rectangle {
                        radius: window.radiusPill
                        color: window.subtleBgColor
                        implicitHeight: langSegRow.implicitHeight + 4
                        implicitWidth: langSegRow.implicitWidth + 4

                        RowLayout {
                            id: langSegRow
                            anchors.centerIn: parent
                            spacing: 2

                            Button {
                                text: i18n.strings.langEn
                                implicitHeight: 28
                                hoverEnabled: true
                                onClicked: i18n.setLanguage("en")
                                background: Rectangle {
                                    radius: window.radiusPill
                                    color: !i18n.isChinese ? app.brand.primary : (parent.hovered ? window.hoverBgColor : "transparent")
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: !i18n.isChinese ? window.fgColorOnPrimary : window.mutedFgColor
                                    font.pixelSize: 13
                                    font.weight: !i18n.isChinese ? Font.DemiBold : Font.Normal
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: 12
                                    rightPadding: 12
                                }
                            }

                            Button {
                                text: i18n.strings.langZh
                                implicitHeight: 28
                                hoverEnabled: true
                                onClicked: i18n.setLanguage("zh-CN")
                                background: Rectangle {
                                    radius: window.radiusPill
                                    color: i18n.isChinese ? app.brand.primary : (parent.hovered ? window.hoverBgColor : "transparent")
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: i18n.isChinese ? window.fgColorOnPrimary : window.mutedFgColor
                                    font.pixelSize: 13
                                    font.weight: i18n.isChinese ? Font.DemiBold : Font.Normal
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: 12
                                    rightPadding: 12
                                }
                            }
                        }
                    }
                }
            }

            // Downloads & Mirror summary card
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                radius: window.radiusCard
                color: window.cardColor
                border.color: window.borderColor
                border.width: 1
                implicitHeight: dlCol.implicitHeight + 32

                ColumnLayout {
                    id: dlCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    Label {
                        text: i18n.strings.labelDownloadSummary
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        color: window.fgColor
                    }

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WrapAnywhere
                        font.pixelSize: 13
                        lineHeight: 1.35
                        text: i18n.strings.downloadSummaryValue
                            .arg(app.downloadOptions.downloadDir)
                            .arg(mirrorDisplayName(app.downloadOptions.mirrorMode))
                            .arg(app.downloadOptions.autoInstall ? i18n.strings.labelYes : i18n.strings.labelNo)
                        color: window.mutedFgColor
                    }

                    RowLayout {
                        spacing: 8
                        Button {
                            text: i18n.strings.btnDownloadOptions
                            hoverEnabled: true
                            implicitHeight: 34
                            onClicked: downloadOptionsDialog.open()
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
                            text: i18n.strings.btnOpenFolder
                            hoverEnabled: true
                            implicitHeight: 34
                            onClicked: app.openDownloadDirectory()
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
                    }
                }
            }

            // Brand / Bootstrap card
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                radius: window.radiusCard
                color: window.cardColor
                border.color: window.borderColor
                border.width: 1
                implicitHeight: brandCol.implicitHeight + 32

                ColumnLayout {
                    id: brandCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    Label {
                        text: i18n.strings.labelBootstrapUrl
                        color: window.fgColor
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }

                    TextField {
                        id: bootstrap
                        Layout.fillWidth: true
                        implicitHeight: 36
                        text: app.bootstrapUrl
                        placeholderText: "https://"
                        placeholderTextColor: window.mutedFgColor
                        color: window.fgColor
                        leftPadding: 12
                        rightPadding: 12
                        background: Rectangle {
                            radius: window.radiusControl
                            color: window.subtleBgColor
                            border.color: bootstrap.activeFocus ? app.brand.primary : window.borderColor
                            border.width: bootstrap.activeFocus ? 1.5 : 1
                        }
                    }

                    RowLayout {
                        spacing: 8
                        Button {
                            text: i18n.strings.btnSaveAndRefresh
                            hoverEnabled: true
                            implicitHeight: 34
                            onClicked: app.setBootstrapOverride(bootstrap.text)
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
                                leftPadding: 14
                                rightPadding: 14
                            }
                        }
                        Button {
                            text: i18n.strings.btnResetToDefault
                            hoverEnabled: true
                            implicitHeight: 34
                            onClicked: {
                                bootstrap.text = ""
                                app.setBootstrapOverride("")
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
                    }
                }
            }

            // Metadata / Account footer
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 28
                Layout.rightMargin: 28
                Layout.topMargin: 2
                spacing: 16

                Label {
                    visible: app.brand.vendor.length > 0
                    text: i18n.strings.labelVendor.arg(app.brand.vendor)
                    font.pixelSize: 12
                    color: window.mutedFgColor
                }

                Label {
                    visible: app.brand.supportEmail.length > 0
                    text: i18n.strings.labelSupport.arg(app.brand.supportEmail)
                    font.pixelSize: 12
                    color: window.mutedFgColor
                }

                Item { Layout.fillWidth: true }

                Label {
                    visible: app.signedIn
                    text: app.userEmail
                    font.pixelSize: 12
                    color: window.mutedFgColor
                }

                Button {
                    visible: app.signedIn
                    text: i18n.strings.btnSignOut
                    hoverEnabled: true
                    implicitHeight: 32
                    onClicked: app.signOut()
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
                        leftPadding: 12
                        rightPadding: 12
                    }
                }
            }

            Item { Layout.preferredHeight: 16 }
        }
    }
}
