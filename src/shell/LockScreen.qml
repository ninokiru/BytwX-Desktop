import QtQuick as Q
import QtQuick.Controls as C
import QtCore
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Lock Screen (Phase 3) — shown on session lock (logind Lock/Unlock signals).
//
// Displays: blurred wallpaper background, user avatar placeholder, username,
// password field, unlock button. Keyboard: Esc does nothing (must authenticate).
// Mouse: click anywhere focuses password field.
//
// Integration: BxShellService exposes `locked` property (from logind).
// When locked=true, shell shows this overlay on top of everything.
Q.Rectangle {
    id: lockScreen

    // Visible when session is locked (bound by Shell.qml)
    property bool locked: false

    // Authentication state (PAM via BxAuth — L7; P0 review: no fake unlock)
    property bool authBusy: false
    property string authError: ""

    function tryUnlock() {
        if (authBusy || !BxAuth.available) return // fail closed
        authError = ""
        authBusy = true
        BxAuth.authenticate(passwordField.text)
    }

    Q.Component.onCompleted: {
        BxAuth.finished.connect(function(success, message) {
            authBusy = false
            if (success) {
                locked = false
                passwordField.text = ""
                authError = ""
            } else {
                authError = message || qsTr("Authentication failed")
                passwordField.selectAll()
                passwordField.forceActiveFocus()
            }
        })
    }

    anchors.fill: parent
    visible: locked
    z: 1000 // Above everything else

    // Blur wallpaper background (simplified — solid dark overlay for now)
    color: Qt.rgba(0, 0, 0, 0.7)

    Q.Column {
        anchors.centerIn: parent
        spacing: Theme.space6

        // User avatar placeholder (circle with initial)
        Q.Rectangle {
            width: 96
            height: 96
            radius: 48
            color: Theme.surfaceRaised
            anchors.horizontalCenter: parent.horizontalCenter

            Text {
                anchors.centerIn: parent
                text: (BxSettings.values["user.name"] || "U").charAt(0).toUpperCase()
                font.pixelSize: Theme.sizeDisplay
                font.weight: Q.Font.SemiBold
                color: Theme.textPrimary
            }
        }

        // Username
        Text {
            text: BxSettings.values["user.name"] || "User"
            font.pixelSize: Theme.sizeHeading1
            font.weight: Q.Font.SemiBold
            color: Theme.textPrimary
            anchors.horizontalCenter: parent.horizontalCenter
        }

        // Password field
        TextField {
            id: passwordField
            width: 280
            placeholderText: qsTr("Password")
            echoMode: Q.TextInput.Password
            enabled: !authBusy && BxAuth.available
            onAccepted: lockScreen.tryUnlock()

            Q.Keys.onEscapePressed: event => {
                // Ignore Esc — must authenticate
                event.accepted = true
            }
        }

        // Unlock button — PAM authentication only (L7). There is NO unlock
        // path without verified credentials; builds without PAM show a
        // disabled button (fail closed, P0 review).
        Button {
            id: unlockButton
            text: authBusy ? qsTr("Verifying…")
                           : (BxAuth.available ? qsTr("Unlock")
                                               : qsTr("Unlock unavailable"))
            enabled: !authBusy && BxAuth.available
            kind: "filled"
            anchors.horizontalCenter: parent.horizontalCenter
            onClicked: lockScreen.tryUnlock()
        }

        // Auth feedback (error / busy hint)
        Text {
            text: authBusy ? qsTr("Verifying password…") : authError
            visible: authBusy || authError !== ""
            font.pixelSize: Theme.sizeCaption
            color: authBusy ? Theme.textSecondary : Theme.error
            anchors.horizontalCenter: parent.horizontalCenter
        }

        // Hint text
        Text {
            text: qsTr("Press Enter or click Unlock")
            visible: BxAuth.available && !authBusy
            font.pixelSize: Theme.sizeCaption
            color: Theme.textSecondary
            anchors.horizontalCenter: parent.horizontalCenter
        }
    }

    // Auto-focus password field when lock screen appears
    onLockedChanged: {
        if (locked) {
            passwordField.forceActiveFocus()
        }
    }

    // Click anywhere to focus password field
    Q.MouseArea {
        anchors.fill: parent
        onClicked: passwordField.forceActiveFocus()
    }
}