import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dlg
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(parent ? parent.width - 48 : 540, 540)
    padding: 20
    title: i18n.strings.dlgDownloadTitle

    property string draftDir: ""
    property string draftWatchDir: ""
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
        draftWatchDir = opts.watchDir || ""
        draftMirrorMode = opts.mirrorMode || "direct"
        draftCustomMirror = opts.customMirrorPrefix || ""
        draftAutoInstall = opts.autoInstall !== undefined ? Boolean(opts.autoInstall) : true
        draftFallbackBrowser = opts.fallbackToBrowser !== undefined ? Boolean(opts.fallbackToBrowser) : true
        const idx = mirrorModes.indexOf(draftMirrorMode)
        mirrorCombo.currentIndex = idx >= 0 ? idx : 0
    }

    onOpened: loadFromApp()

    background: Rectangle {
        color: window.cardColor
        radius: window.radiusDialog
        border.color: window.borderColor
        border.width: 1
    }

    header: Rectangle {
        color: "transparent"
        implicitHeight: titleLabel.implicitHeight + 28

        Label {
            id: titleLabel
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 22
            anchors.rightMargin: 22
            anchors.topMargin: 8
            text: i18n.strings.dlgDownloadTitle
            font.pixelSize: 18
            font.weight: Font.DemiBold
            color: window.fgColor
        }
    }

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            text: i18n.strings.labelDownloadDir
            color: window.fgColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TextField {
                id: dirField
                Layout.fillWidth: true
                implicitHeight: 36
                text: dlg.draftDir
                color: window.fgColor
                leftPadding: 12
                rightPadding: 12
                onTextChanged: dlg.draftDir = text
                background: Rectangle {
                    radius: window.radiusControl
                    color: window.subtleBgColor
                    border.color: dirField.activeFocus ? app.brand.primary : window.borderColor
                    border.width: dirField.activeFocus ? 1.5 : 1
                }
            }

            Button {
                text: i18n.strings.btnOpenFolder
                hoverEnabled: true
                implicitHeight: 36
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
                    leftPadding: 12
                    rightPadding: 12
                }
            }
        }

        Label {
            text: i18n.strings.labelWatchDir
            color: window.fgColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TextField {
                id: watchDirField
                Layout.fillWidth: true
                implicitHeight: 36
                text: dlg.draftWatchDir
                color: window.fgColor
                leftPadding: 12
                rightPadding: 12
                onTextChanged: dlg.draftWatchDir = text
                background: Rectangle {
                    radius: window.radiusControl
                    color: window.subtleBgColor
                    border.color: watchDirField.activeFocus ? app.brand.primary : window.borderColor
                    border.width: watchDirField.activeFocus ? 1.5 : 1
                }
            }

            Button {
                text: i18n.strings.btnOpenFolder
                hoverEnabled: true
                implicitHeight: 36
                onClicked: app.openWatchDirectory()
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

        Label {
            text: i18n.strings.labelMirror
            color: window.fgColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }

        ComboBox {
            id: mirrorCombo
            Layout.fillWidth: true
            implicitHeight: 36
            model: dlg.mirrorLabels
            onActivated: function(index) {
                dlg.draftMirrorMode = dlg.mirrorModes[index]
            }
            background: Rectangle {
                radius: window.radiusControl
                color: window.subtleBgColor
                border.color: mirrorCombo.activeFocus ? app.brand.primary : window.borderColor
                border.width: mirrorCombo.activeFocus ? 1.5 : 1
            }
            contentItem: Text {
                leftPadding: 12
                rightPadding: 28
                text: mirrorCombo.displayText
                color: window.fgColor
                font.pixelSize: 13
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: dlg.draftMirrorMode === "custom"
            spacing: 5

            Label {
                text: i18n.strings.labelCustomMirror
                font.pixelSize: 12
                color: window.mutedFgColor
            }

            TextField {
                id: customMirrorField
                Layout.fillWidth: true
                implicitHeight: 36
                text: dlg.draftCustomMirror
                placeholderText: i18n.strings.placeholderCustomMirror
                placeholderTextColor: window.mutedFgColor
                color: window.fgColor
                leftPadding: 12
                rightPadding: 12
                onTextChanged: dlg.draftCustomMirror = text
                background: Rectangle {
                    radius: window.radiusControl
                    color: window.subtleBgColor
                    border.color: customMirrorField.activeFocus ? app.brand.primary : window.borderColor
                    border.width: customMirrorField.activeFocus ? 1.5 : 1
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            radius: window.radiusControl
            color: window.subtleBgColor
            border.color: window.borderColor
            border.width: 1
            implicitHeight: previewCol.implicitHeight + 20

            ColumnLayout {
                id: previewCol
                anchors.fill: parent
                anchors.margins: 10
                spacing: 4

                Label {
                    text: i18n.strings.labelMirrorPreview
                    font.pixelSize: 11
                    color: window.mutedFgColor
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
                font.pixelSize: 13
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
                font.pixelSize: 13
                leftPadding: parent.indicator.width + parent.spacing
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
            }
        }
    }

    footer: Rectangle {
        color: "transparent"
        implicitHeight: footerRow.implicitHeight + 28

        RowLayout {
            id: footerRow
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            anchors.bottomMargin: 16
            spacing: 10

            Button {
                text: i18n.strings.btnResetDefaults
                hoverEnabled: true
                implicitHeight: 34
                onClicked: {
                    app.resetDownloadOptions()
                    dlg.loadFromApp()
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

            Item { Layout.fillWidth: true }

            Button {
                text: i18n.strings.btnCancel
                hoverEnabled: true
                implicitHeight: 34
                onClicked: dlg.reject()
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
                text: i18n.strings.btnSave
                hoverEnabled: true
                implicitHeight: 34
                onClicked: {
                    if (app.saveDownloadOptions(
                            dlg.draftDir,
                            dlg.draftMirrorMode,
                            dlg.draftCustomMirror,
                            dlg.draftAutoInstall,
                            dlg.draftFallbackBrowser,
                            dlg.draftWatchDir)) {
                        dlg.accept()
                    }
                }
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
