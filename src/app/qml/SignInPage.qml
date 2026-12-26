import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    background: Rectangle { color: window.bgColor }

    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 18
        radius: window.radiusPill
        color: window.subtleBgColor
        implicitHeight: langSwitchRow.implicitHeight + 4
        implicitWidth: langSwitchRow.implicitWidth + 4

        RowLayout {
            id: langSwitchRow
            anchors.centerIn: parent
            spacing: 2

            Button {
                text: i18n.strings.langEn
                implicitHeight: 26
                hoverEnabled: true
                onClicked: i18n.setLanguage("en")
                background: Rectangle {
                    radius: window.radiusPill
                    color: !i18n.isChinese ? app.brand.primary : (parent.hovered ? window.hoverBgColor : "transparent")
                }
                contentItem: Text {
                    text: parent.text
                    color: !i18n.isChinese ? window.fgColorOnPrimary : window.mutedFgColor
                    font.pixelSize: 12
                    font.weight: !i18n.isChinese ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 10
                    rightPadding: 10
                }
            }

            Button {
                text: i18n.strings.langZh
                implicitHeight: 26
                hoverEnabled: true
                onClicked: i18n.setLanguage("zh-CN")
                background: Rectangle {
                    radius: window.radiusPill
                    color: i18n.isChinese ? app.brand.primary : (parent.hovered ? window.hoverBgColor : "transparent")
                }
                contentItem: Text {
                    text: parent.text
                    color: i18n.isChinese ? window.fgColorOnPrimary : window.mutedFgColor
                    font.pixelSize: 12
                    font.weight: i18n.isChinese ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 10
                    rightPadding: 10
                }
            }
        }
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 412)
        implicitHeight: signInCol.implicitHeight + 56
        radius: window.radiusDialog
        color: window.cardColor
        border.color: window.borderColor
        border.width: 1

        ColumnLayout {
            id: signInCol
            anchors.fill: parent
            anchors.margins: 28
            spacing: 14

            Image {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 84
                Layout.preferredHeight: 84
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
                font.pixelSize: 22
                font.weight: Font.DemiBold
                color: window.fgColor
            }

            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: app.brand.description
                font.pixelSize: 13
                lineHeight: 1.35
                color: window.mutedFgColor
            }

            Item { Layout.preferredHeight: 4 }

            Button {
                id: oidcSignInButton
                Layout.fillWidth: true
                implicitHeight: 40
                visible: Boolean(app.brand.oidcEnabled)
                text: i18n.strings.btnSignInOidc
                enabled: !app.busy && app.accountConfigured
                hoverEnabled: true
                onClicked: app.signInWithOidc()
                background: Rectangle {
                    radius: window.radiusControl
                    color: app.brand.primary
                    opacity: !oidcSignInButton.enabled ? 0.45 : (oidcSignInButton.down ? 0.82 : (oidcSignInButton.hovered ? 0.92 : 1.0))
                }
                contentItem: Text {
                    text: oidcSignInButton.text
                    color: window.fgColorOnPrimary
                    font.pixelSize: 14
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            TextField {
                id: email
                Layout.fillWidth: true
                implicitHeight: 38
                visible: !Boolean(app.brand.oidcEnabled)
                placeholderText: i18n.strings.placeholderEmail
                placeholderTextColor: window.mutedFgColor
                color: window.fgColor
                leftPadding: 12
                rightPadding: 12
                inputMethodHints: Qt.ImhEmailCharactersOnly
                background: Rectangle {
                    radius: window.radiusControl
                    color: window.subtleBgColor
                    border.color: email.activeFocus ? app.brand.primary : window.borderColor
                    border.width: email.activeFocus ? 1.5 : 1
                }
            }

            TextField {
                id: password
                Layout.fillWidth: true
                implicitHeight: 38
                visible: !Boolean(app.brand.oidcEnabled)
                placeholderText: i18n.strings.placeholderPassword
                placeholderTextColor: window.mutedFgColor
                color: window.fgColor
                leftPadding: 12
                rightPadding: 12
                echoMode: TextInput.Password
                onAccepted: signInButton.clicked()
                background: Rectangle {
                    radius: window.radiusControl
                    color: window.subtleBgColor
                    border.color: password.activeFocus ? app.brand.primary : window.borderColor
                    border.width: password.activeFocus ? 1.5 : 1
                }
            }

            Button {
                id: signInButton
                Layout.fillWidth: true
                implicitHeight: 40
                visible: !Boolean(app.brand.oidcEnabled)
                text: i18n.strings.btnSignIn
                enabled: !app.busy && app.accountConfigured && email.text.length > 0 && password.text.length > 0
                hoverEnabled: true
                onClicked: {
                    app.signIn(email.text, password.text)
                    password.clear()
                }
                background: Rectangle {
                    radius: window.radiusControl
                    color: app.brand.primary
                    opacity: !signInButton.enabled ? 0.45 : (signInButton.down ? 0.82 : (signInButton.hovered ? 0.92 : 1.0))
                }
                contentItem: Text {
                    text: signInButton.text
                    color: window.fgColorOnPrimary
                    font.pixelSize: 14
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                visible: app.busy
                running: app.busy
            }
        }
    }
}
