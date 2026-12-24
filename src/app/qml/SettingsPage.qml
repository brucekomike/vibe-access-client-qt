import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: window.bgColor }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 12

        Label {
            text: qsTr("Settings")
            font.pixelSize: 20
            font.bold: true
            color: window.fgColor
        }

        Label {
            text: qsTr("Bootstrap URL (branding)")
            color: window.fgColor
        }

        TextField {
            id: bootstrap
            Layout.fillWidth: true
            text: app.bootstrapUrl
            placeholderText: "https://"
        }

        RowLayout {
            Button {
                text: qsTr("Save and refresh")
                onClicked: app.setBootstrapOverride(bootstrap.text)
            }
            Button {
                text: qsTr("Reset to default")
                onClicked: {
                    bootstrap.text = ""
                    app.setBootstrapOverride("")
                }
            }
        }

        Label {
            visible: app.brand.vendor.length > 0
            text: qsTr("Vendor: %1").arg(app.brand.vendor)
            color: window.fgColor
        }

        Label {
            visible: app.brand.supportEmail.length > 0
            text: qsTr("Support: %1").arg(app.brand.supportEmail)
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
            text: qsTr("Sign out")
            onClicked: app.signOut()
        }
    }
}
