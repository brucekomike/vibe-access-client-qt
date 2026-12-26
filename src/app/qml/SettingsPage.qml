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

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        Label {
            text: i18n.strings.settingsTitle
            font.pixelSize: 20
            font.bold: true
            color: window.fgColor
        }

        // Language selector
        RowLayout {
            spacing: 12
            Label {
                text: i18n.strings.labelLanguage
                color: window.fgColor
                font.bold: true
            }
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
                    leftPadding: 10
                    rightPadding: 10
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
                    leftPadding: 10
                    rightPadding: 10
                }
            }
        }

        // Downloads & Mirror summary
        Rectangle {
            Layout.fillWidth: true
            radius: 8
            color: window.surfaceColor
            implicitHeight: dlCol.implicitHeight + 24

            ColumnLayout {
                id: dlCol
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Label {
                    text: i18n.strings.labelDownloadSummary
                    font.bold: true
                    color: window.fgColor
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WrapAnywhere
                    text: i18n.strings.downloadSummaryValue
                        .arg(app.downloadOptions.downloadDir)
                        .arg(mirrorDisplayName(app.downloadOptions.mirrorMode))
                        .arg(app.downloadOptions.autoInstall ? i18n.strings.labelYes : i18n.strings.labelNo)
                    color: window.fgColor
                    opacity: 0.85
                }

                RowLayout {
                    spacing: 8
                    Button {
                        text: i18n.strings.btnDownloadOptions
                        onClicked: downloadOptionsDialog.open()
                    }
                    Button {
                        text: i18n.strings.btnOpenFolder
                        onClicked: app.openDownloadDirectory()
                    }
                }
            }
        }

        Label {
            text: i18n.strings.labelBootstrapUrl
            color: window.fgColor
            font.bold: true
        }

        TextField {
            id: bootstrap
            Layout.fillWidth: true
            text: app.bootstrapUrl
            placeholderText: "https://"
        }

        RowLayout {
            Button {
                text: i18n.strings.btnSaveAndRefresh
                onClicked: app.setBootstrapOverride(bootstrap.text)
            }
            Button {
                text: i18n.strings.btnResetToDefault
                onClicked: {
                    bootstrap.text = ""
                    app.setBootstrapOverride("")
                }
            }
        }

        Label {
            visible: app.brand.vendor.length > 0
            text: i18n.strings.labelVendor.arg(app.brand.vendor)
            color: window.fgColor
        }

        Label {
            visible: app.brand.supportEmail.length > 0
            text: i18n.strings.labelSupport.arg(app.brand.supportEmail)
            color: window.fgColor
        }

        Item { Layout.fillHeight: true }

        Label {
            visible: app.signedIn
            text: app.userEmail
            color: window.fgColor
            opacity: 0.7
        }

        Button {
            visible: app.signedIn
            text: i18n.strings.btnSignOut
            onClicked: app.signOut()
        }
    }
}
