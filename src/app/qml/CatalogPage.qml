import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: window.bgColor }

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12
        clip: true
        model: app.catalog

        delegate: Rectangle {
            id: card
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
            implicitHeight: Math.max(98, cardRow.implicitHeight + 30)
            radius: window.radiusCard
            color: cardHover.hovered ? (window.isDark ? "#2A2A2F" : "#FAFAFC") : window.cardColor
            border.color: window.borderColor
            border.width: 1

            HoverHandler {
                id: cardHover
            }

            RowLayout {
                id: cardRow
                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                anchors.topMargin: 15
                anchors.bottomMargin: 15
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5

                    RowLayout {
                        spacing: 8
                        Label {
                            text: name
                            font.weight: Font.DemiBold
                            font.pixelSize: 15
                            color: window.fgColor
                        }
                        Rectangle {
                            visible: platform.length > 0
                            radius: window.radiusPill
                            color: window.subtleBgColor
                            implicitWidth: platLabel.implicitWidth + 14
                            implicitHeight: platLabel.implicitHeight + 4
                            Label {
                                id: platLabel
                                anchors.centerIn: parent
                                text: platform
                                font.pixelSize: 10
                                font.weight: Font.Medium
                                color: window.mutedFgColor
                            }
                        }
                        Label {
                            visible: sizeBytes > 0
                            text: app.formatBytes(sizeBytes)
                            font.pixelSize: 11
                            color: window.mutedFgColor
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: description
                        font.pixelSize: 13
                        color: window.mutedFgColor
                        elide: Text.ElideRight
                    }

                    Label {
                        text: i18n.strings.channelInstalledMeta
                            .arg(channelVersion)
                            .arg(installedVersion.length > 0 ? installedVersion : i18n.strings.labelInstalledNone)
                        font.pixelSize: 12
                        color: window.mutedFgColor
                    }

                    ProgressBar {
                        id: dlProgress
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        visible: progress >= 0
                        from: 0
                        to: 1
                        value: Math.max(0, progress)
                        implicitHeight: 6
                        background: Rectangle {
                            radius: 3
                            color: window.subtleBgColor
                        }
                        contentItem: Item {
                            Rectangle {
                                width: dlProgress.visualPosition * parent.width
                                height: parent.height
                                radius: 3
                                color: app.brand.primary
                            }
                        }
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
                            hoverEnabled: true
                            implicitHeight: 34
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
                                radius: window.radiusControl
                                color: action === "none"
                                    ? (parent.hovered ? window.hoverBgColor : window.subtleBgColor)
                                    : app.brand.primary
                                opacity: !parent.enabled ? 0.45 : (parent.down ? 0.82 : (parent.hovered && action !== "none" ? 0.92 : 1.0))
                            }
                            contentItem: Text {
                                text: parent.text
                                color: action === "none" ? window.fgColor : window.fgColorOnPrimary
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                leftPadding: 14
                                rightPadding: 14
                            }
                        }

                        Button {
                            visible: downloadUrl.length > 0
                            hoverEnabled: true
                            implicitHeight: 34
                            text: i18n.strings.btnBrowser
                            onClicked: app.openDownloadInBrowser(productId)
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
                    }

                    Label {
                        Layout.alignment: Qt.AlignRight
                        visible: action === "none"
                        text: i18n.strings.labelUpToDate
                        font.pixelSize: 11
                        color: window.mutedFgColor
                    }

                    Label {
                        Layout.alignment: Qt.AlignRight
                        visible: action === "unavailable"
                        text: i18n.strings.labelUnavailable
                        font.pixelSize: 12
                        color: window.mutedFgColor
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.centerIn: parent
        visible: list.count === 0
        width: Math.min(parent.width - 48, 380)
        implicitHeight: emptyCol.implicitHeight + 48
        radius: window.radiusDialog
        color: window.cardColor
        border.color: window.borderColor
        border.width: 1

        ColumnLayout {
            id: emptyCol
            anchors.fill: parent
            anchors.margins: 24
            spacing: 10

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: i18n.strings.emptyCatalog
                font.pixelSize: 16
                font.weight: Font.DemiBold
                color: window.fgColor
            }

            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: i18n.strings.emptyCatalogHint
                font.pixelSize: 13
                color: window.mutedFgColor
            }

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 6
                spacing: 10

                Button {
                    text: i18n.strings.btnRefresh
                    enabled: !app.busy
                    hoverEnabled: true
                    implicitHeight: 34
                    onClicked: app.refresh()
                    background: Rectangle {
                        radius: window.radiusControl
                        color: app.brand.primary
                        opacity: !parent.enabled ? 0.45 : (parent.hovered ? 0.92 : 1.0)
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
            }
        }
    }
}
