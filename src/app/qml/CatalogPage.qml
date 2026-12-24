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

            width: ListView.view.width
            height: 88
            radius: 8
            color: window.surfaceColor

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        text: name
                        font.bold: true
                        color: window.fgColor
                    }
                    Label {
                        Layout.fillWidth: true
                        text: description
                        color: window.fgColor
                        opacity: 0.8
                        elide: Text.ElideRight
                    }
                    Label {
                        text: qsTr("Channel %1 · Installed %2").arg(channelVersion)
                            .arg(installedVersion.length > 0 ? installedVersion : qsTr("none"))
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

                Button {
                    visible: action === "install" || action === "update"
                    enabled: !app.busy && progress < 0
                    text: action === "update" ? qsTr("Update") : qsTr("Install")
                    onClicked: app.install(productId)
                    background: Rectangle {
                        radius: 6
                        color: app.brand.primary
                        opacity: parent.enabled ? 1.0 : 0.5
                    }
                    contentItem: Text {
                        text: parent.text
                        color: window.fgColorOnPrimary
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                Label {
                    visible: action === "none"
                    text: qsTr("Up to date")
                    color: window.fgColor
                }

                Label {
                    visible: action === "unavailable"
                    text: qsTr("Not available here")
                    color: window.fgColor
                    opacity: 0.6
                }
            }
        }
    }

    Label {
        anchors.centerIn: parent
        visible: list.count === 0
        text: qsTr("No products to show yet")
        color: window.fgColor
        opacity: 0.6
    }
}
