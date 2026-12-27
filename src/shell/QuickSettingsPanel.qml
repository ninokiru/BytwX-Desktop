import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// Quick Settings panel (M3.6) — wired to real platform daemons via BxQuick.
// Tiles reflect live state; unsupported hardware hides honestly (dev rule 8).
Popover {
    id: root

    width: 380
    height: content.implicitHeight + Theme.space4 * 2

    contentItem: Q.Column {
        id: content
        spacing: Theme.space3

        Q.Grid {
            columns: 2
            columnSpacing: Theme.space2
            rowSpacing: Theme.space2
            width: parent.width

            Button {
                width: (parent.width - Theme.space2) / 2
                text: BxQuick.wirelessEnabled ? qsTr("Wi-Fi on") : qsTr("Wi-Fi off")
                kind: BxQuick.wirelessEnabled ? "filled" : "outlined"
                onClicked: BxQuick.setWirelessEnabled(!BxQuick.wirelessEnabled)
            }

            Button {
                width: (parent.width - Theme.space2) / 2
                visible: BxQuick.bluetoothAvailable
                text: BxQuick.bluetoothPowered ? qsTr("Bluetooth on") : qsTr("Bluetooth off")
                kind: BxQuick.bluetoothPowered ? "filled" : "outlined"
                onClicked: BxQuick.setBluetoothPowered(!BxQuick.bluetoothPowered)
            }

            Button {
                width: (parent.width - Theme.space2) / 2
                visible: !BxQuick.bluetoothAvailable
                text: BxQuick.doNotDisturb ? qsTr("DND on") : qsTr("Do not disturb")
                kind: BxQuick.doNotDisturb ? "filled" : "outlined"
                onClicked: BxQuick.doNotDisturb = !BxQuick.doNotDisturb
            }
        }

        Surface {
            width: parent.width
            height: visible ? Theme.controlHeight + Theme.space3 : 0
            radius: Theme.radiusSm
            elevation: 0
            visible: BxQuick.hasBacklight

            L.RowLayout {
                anchors.fill: parent
                anchors.margins: Theme.space2
                spacing: Theme.space2

                Icon { name: "set-display"; size: 16; color: Theme.textSecondary }
                Slider {
                    Layout.fillWidth: true
                    from: 0
                    to: 100
                    value: BxQuick.brightness
                    onMoved: BxQuick.setBrightness(value)
                }
            }
        }

        L.RowLayout {
            width: parent.width
            spacing: Theme.space2
            visible: BxQuick.batteryStatus !== "NotPresent"

            Icon { name: "set-power"; size: 16; color: Theme.textSecondary }
            Text {
                variant: "body"
                text: BxQuick.batteryStatus + " — " + BxQuick.batteryPercent + "%"
                color: Theme.textPrimary
                Layout.fillWidth: true
            }
        }

        Divider { width: parent.width }

        Button {
            text: qsTr("All settings")
            kind: "ghost"
            onClicked: {
                BxApps.launchByName("Settings")
                root.close()
            }
        }
    }
}
