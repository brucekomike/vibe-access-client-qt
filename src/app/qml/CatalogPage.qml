import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: window.bgColor }

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8
        clip: true
        model: app.catalog

        delegate: Rectangle {
            required property string productId
            required property string name
            required property string description
            required property string channelVersion
            required property string installedVersion
            required property string action
            required property real progress
            required property string downloadUrl
            required property real sizeBytes
            required property string platform

            width: ListView.view.width
            implicitHeight: Math.max(96, cardRow.implicitHeight + 24)
            radius: 8
            color: window.surfaceColor

            RowLayout {
                id: cardRow
                anchors.fill: parent
                anchors.margins: 12
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    RowLayout {
                        spacing: 8
                        Label {
                            text: name
                            font.bold: true
                            font.pixelSize: 15
                            color: window.fgColor
                        }
                        Rectangle {
                            visible: platform.length > 0
                            radius: 4
                            color: window.isDark ? "#3A3A3C" : "#E5E5EA"
                            implicitWidth: platLabel.implicitWidth + 10
                            implicitHeight: platLabel.implicitHeight + 4
                            Label {
                                id: platLabel
                                anchors.centerIn: parent
                                text: platform
                                font.pixelSize: 10
                                color: window.fgColor
                            }
                        }
                        Label {
                            visible: sizeBytes > 0
                            text: app.formatBytes(sizeBytes)
                            font.pixelSize: 11
                            color: window.fgColor
                            opacity: 0.65
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: description
                        color: window.fgColor
                        opacity: 0.8
                        elide: Text.ElideRight
                    }

                    Label {
                        text: i18n.strings.channelInstalledMeta
                            .arg(channelVersion)
                            .arg(installedVersion.length > 0 ? installedVersion : i18n.strings.labelInstalledNone)
                        font.pixelSize: 12
                        color: window.fgColor
                        opacity: 0.7
                    }

                    ProgressBar {
                        Layout.fillWidth: true
                        visible: progress >= 0
                        from: 0
                        to: 1
                        value: Math.max(0, progress)
                    }
                }

                ColumnLayout {
                    spacing: 6
                    Layout.alignment: Qt.AlignVCenter

                    RowLayout {
                        spacing: 8

                        Button {
                            visible: action === "install" || action === "update" || action === "none"
                            enabled: !app.busy && progress < 0
                            text: {
                                if (!app.downloadOptions.autoInstall && action !== "none")
                                    return i18n.strings.btnDownload
                                if (action === "update")
                                    return i18n.strings.btnUpdate
                                if (action === "none")
                                    return i18n.strings.btnReinstall
                                return i18n.strings.btnInstall
                            }
                            onClicked: app.install(productId)
                            background: Rectangle {
                                radius: 6
                                color: action === "none" ? (window.isDark ? "#3A3A3C" : "#E5E5EA") : app.brand.primary
                                opacity: parent.enabled ? 1.0 : 0.5
                            }
                            contentItem: Text {
                                text: parent.text
                                color: action === "none" ? window.fgColor : window.fgColorOnPrimary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                leftPadding: 12
                                rightPadding: 12
                            }
                        }

                        Button {
                            visible: downloadUrl.length > 0
                            text: i18n.strings.btnBrowser
                            onClicked: app.openDownloadInBrowser(productId)
                        }
                    }

                    Label {
                        Layout.alignment: Qt.AlignRight
                        visible: action === "none"
                        text: i18n.strings.labelUpToDate
                        font.pixelSize: 11
                        color: window.fgColor
                        opacity: 0.75
                    }

                    Label {
                        Layout.alignment: Qt.AlignRight
                        visible: action === "unavailable"
                        text: i18n.strings.labelUnavailable
                        font.pixelSize: 12
                        color: window.fgColor
                        opacity: 0.6
                    }
                }
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        visible: list.count === 0
        spacing: 10

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: i18n.strings.emptyCatalog
            font.pixelSize: 16
            font.bold: true
            color: window.fgColor
            opacity: 0.75
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: i18n.strings.emptyCatalogHint
            color: window.fgColor
            opacity: 0.6
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            Button {
                text: i18n.strings.btnRefresh
                enabled: !app.busy
                onClicked: app.refresh()
            }

            Button {
                text: i18n.strings.btnDownloadOptions
                onClicked: downloadOptionsDialog.open()
            }
        }
    }
}
