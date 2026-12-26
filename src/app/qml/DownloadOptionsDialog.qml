import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dlg
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(parent ? parent.width - 48 : 560, 560)
    title: i18n.strings.dlgDownloadTitle

    property string draftDir: ""
    property string draftMirrorMode: "direct"
    property string draftCustomMirror: ""
    property bool draftAutoInstall: true
    property bool draftFallbackBrowser: true

    readonly property var mirrorModes: ["direct", "ghproxy.net", "gh-proxy.com", "custom"]
    readonly property var mirrorLabels: [
        i18n.strings.mirrorDirect,
        i18n.strings.mirrorGhProxyNet,
        i18n.strings.mirrorGhProxyCom,
        i18n.strings.mirrorCustom
    ]

    function loadFromApp() {
        const opts = app.downloadOptions
        draftDir = opts.downloadDir || ""
        draftMirrorMode = opts.mirrorMode || "direct"
        draftCustomMirror = opts.customMirrorPrefix || ""
        draftAutoInstall = opts.autoInstall !== undefined ? Boolean(opts.autoInstall) : true
        draftFallbackBrowser = opts.fallbackToBrowser !== undefined ? Boolean(opts.fallbackToBrowser) : true
        const idx = mirrorModes.indexOf(draftMirrorMode)
        mirrorCombo.currentIndex = idx >= 0 ? idx : 0
    }

    onOpened: loadFromApp()

    background: Rectangle {
        color: window.surfaceColor
        radius: 10
        border.color: window.isDark ? "#48484A" : "#D1D1D6"
        border.width: 1
    }

    header: Rectangle {
        color: "transparent"
        implicitHeight: titleLabel.implicitHeight + 24

        Label {
            id: titleLabel
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.margins: 16
            text: i18n.strings.dlgDownloadTitle
            font.pixelSize: 18
            font.bold: true
            color: window.fgColor
        }
    }

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            text: i18n.strings.labelDownloadDir
            color: window.fgColor
            font.bold: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TextField {
                id: dirField
                Layout.fillWidth: true
                text: dlg.draftDir
                onTextChanged: dlg.draftDir = text
            }

            Button {
                text: i18n.strings.btnOpenFolder
                onClicked: app.openDownloadDirectory()
            }
        }

        Label {
            text: i18n.strings.labelMirror
            color: window.fgColor
            font.bold: true
        }

        ComboBox {
            id: mirrorCombo
            Layout.fillWidth: true
            model: dlg.mirrorLabels
            onActivated: function(index) {
                dlg.draftMirrorMode = dlg.mirrorModes[index]
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: dlg.draftMirrorMode === "custom"
            spacing: 4

            Label {
                text: i18n.strings.labelCustomMirror
                color: window.fgColor
            }

            TextField {
                Layout.fillWidth: true
                text: dlg.draftCustomMirror
                placeholderText: i18n.strings.placeholderCustomMirror
                onTextChanged: dlg.draftCustomMirror = text
            }
        }

        Rectangle {
            Layout.fillWidth: true
            radius: 6
            color: window.bgColor
            implicitHeight: previewCol.implicitHeight + 16

            ColumnLayout {
                id: previewCol
                anchors.fill: parent
                anchors.margins: 8
                spacing: 4

                Label {
                    text: i18n.strings.labelMirrorPreview
                    font.pixelSize: 11
                    color: window.fgColor
                    opacity: 0.7
                }

                Label {
                    Layout.fillWidth: true
                    text: app.previewMirrorUrl(dlg.draftMirrorMode, dlg.draftCustomMirror)
                    font.pixelSize: 11
                    font.family: "Menlo, Consolas, monospace"
                    color: window.fgColor
                    wrapMode: Text.WrapAnywhere
                }
            }
        }

        CheckBox {
            Layout.fillWidth: true
            checked: dlg.draftAutoInstall
            text: i18n.strings.checkAutoInstall
            onToggled: dlg.draftAutoInstall = checked
            contentItem: Text {
                text: parent.text
                color: window.fgColor
                leftPadding: parent.indicator.width + parent.spacing
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
            }
        }

        CheckBox {
            Layout.fillWidth: true
            checked: dlg.draftFallbackBrowser
            text: i18n.strings.checkFallbackBrowser
            onToggled: dlg.draftFallbackBrowser = checked
            contentItem: Text {
                text: parent.text
                color: window.fgColor
                leftPadding: parent.indicator.width + parent.spacing
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
            }
        }
    }

    footer: Rectangle {
        color: "transparent"
        implicitHeight: footerRow.implicitHeight + 24

        RowLayout {
            id: footerRow
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            Button {
                text: i18n.strings.btnResetDefaults
                onClicked: {
                    app.resetDownloadOptions()
                    dlg.loadFromApp()
                }
            }

            Item { Layout.fillWidth: true }

            Button {
                text: i18n.strings.btnCancel
                onClicked: dlg.reject()
            }

            Button {
                text: i18n.strings.btnSave
                onClicked: {
                    if (app.saveDownloadOptions(
                            dlg.draftDir,
                            dlg.draftMirrorMode,
                            dlg.draftCustomMirror,
                            dlg.draftAutoInstall,
                            dlg.draftFallbackBrowser)) {
                        dlg.accept()
                    }
                }
                background: Rectangle {
                    radius: 6
                    color: app.brand.primary
                }
                contentItem: Text {
                    text: parent.text
                    color: window.fgColorOnPrimary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                    rightPadding: 12
                }
            }
        }
    }
}
