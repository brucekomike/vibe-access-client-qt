import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: window.bgColor }

    RowLayout {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 16
        spacing: 4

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
                leftPadding: 8
                rightPadding: 8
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
                leftPadding: 8
                rightPadding: 8
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 380)
        spacing: 12

        Image {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 96
            Layout.preferredHeight: 96
            source: (window.isDark && app.brand.logoDark) ? app.brand.logoDark : (app.brand.logo || "qrc:/logo.svg")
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
            color: window.fgColor
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: app.brand.description
            color: window.fgColor
            opacity: 0.8
        }

        Button {
            id: oidcSignInButton
            Layout.fillWidth: true
            visible: Boolean(app.brand.oidcEnabled)
            text: i18n.strings.btnSignInOidc
            enabled: !app.busy && app.accountConfigured
            onClicked: app.signInWithOidc()
            background: Rectangle {
                radius: 6
                color: app.brand.primary
                opacity: oidcSignInButton.enabled ? 1.0 : 0.5
            }
            contentItem: Text {
                text: oidcSignInButton.text
                color: window.fgColorOnPrimary
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font: oidcSignInButton.font
            }
        }

        TextField {
            id: email
            Layout.fillWidth: true
            visible: !Boolean(app.brand.oidcEnabled)
            placeholderText: i18n.strings.placeholderEmail
            inputMethodHints: Qt.ImhEmailCharactersOnly
        }

        TextField {
            id: password
            Layout.fillWidth: true
            visible: !Boolean(app.brand.oidcEnabled)
            placeholderText: i18n.strings.placeholderPassword
            echoMode: TextInput.Password
            onAccepted: signInButton.clicked()
        }

        Button {
            id: signInButton
            Layout.fillWidth: true
            visible: !Boolean(app.brand.oidcEnabled)
            text: i18n.strings.btnSignIn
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
                color: window.fgColorOnPrimary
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
