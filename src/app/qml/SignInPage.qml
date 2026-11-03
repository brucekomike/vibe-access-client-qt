import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: app.brand.background }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 380)
        spacing: 12

        Image {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 96
            Layout.preferredHeight: 96
            source: app.brand.logo || "qrc:/logo.svg"
            fillMode: Image.PreserveAspectFit
            onStatusChanged: {
                if (status === Image.Error && source.toString() !== "qrc:/logo.svg")
                    source = "qrc:/logo.svg"
            }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: app.brand.name
            font.pixelSize: 24
            font.bold: true
            color: app.brand.text
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: app.brand.description
            color: app.brand.text
            opacity: 0.8
        }

        TextField {
            id: email
            Layout.fillWidth: true
            placeholderText: qsTr("Email")
            inputMethodHints: Qt.ImhEmailCharactersOnly
        }

        TextField {
            id: password
            Layout.fillWidth: true
            placeholderText: qsTr("Password")
            echoMode: TextInput.Password
            onAccepted: signInButton.clicked()
        }

        Button {
            id: signInButton
            Layout.fillWidth: true
            text: qsTr("Sign in")
            enabled: !app.busy && app.accountConfigured && email.text.length > 0 && password.text.length > 0
            onClicked: {
                app.signIn(email.text, password.text)
                password.clear()
            }
            background: Rectangle {
                radius: 6
                color: app.brand.primary
                opacity: signInButton.enabled ? 1.0 : 0.5
            }
            contentItem: Text {
                text: signInButton.text
                color: app.brand.textOnPrimary
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font: signInButton.font
            }
        }

        BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: app.busy
        }
    }
}
