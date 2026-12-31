import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// Home Center (M4 / Phase 3) — dashboard with system cards, clock, calendar
// and quick actions. All data from platform daemons. Weather: opt-in only.
Popover {
    id: root

    width: 420
    height: content.implicitHeight + Theme.space4 * 2

    // Drives the live clock (a Date() binding alone would freeze at open).
    Q.Timer {
        id: clockTimer
        interval: 15000
        running: root.visible
        repeat: true
        triggeredOnStart: true
        onTriggered: root.now = new Date()
    }

    property date now: new Date()
    onVisibleChanged: if (visible) now = new Date()

    contentItem: Q.Column {
        id: content
        spacing: Theme.space3

        // Clock + date
        L.RowLayout {
            width: parent.width
            Text {
                variant: "heading1"
                text: Qt.formatDateTime(root.now, "HH:mm")
                color: Theme.textPrimary
                L.Layout.fillWidth: true
            }
            Text {
                variant: "body"
                text: Qt.formatDate(root.now, "dddd, d MMMM")
                color: Theme.textSecondary
            }
        }

        Divider { width: parent.width }

        // System overview cards (org.bytwx.Power + SysInfo)
        L.RowLayout {
            width: parent.width
            spacing: Theme.space2

            Card {
                L.Layout.fillWidth: true
                title: qsTr("Battery")
                width: 120
                Text {
                    variant: "heading3"
                    text: BxQuick.batteryStatus !== "NotPresent"
                          ? BxQuick.batteryPercent + "%" : qsTr("AC")
                    color: Theme.textPrimary
                }
            }

            Card {
                L.Layout.fillWidth: true
                title: qsTr("Network")
                Text {
                    variant: "heading3"
                    text: BxQuick.wirelessEnabled ? qsTr("Wi-Fi") : qsTr("Offline")
                    color: Theme.textPrimary
                }
            }
        }

        Divider { width: parent.width }

        // Calendar events (org source: ICS file)
        Text {
            variant: "heading3"
            text: qsTr("Today")
            color: Theme.textSecondary
        }

        Q.Repeater {
            model: {
                const now = new Date()
                return BxCalendar.eventsFor(now.getFullYear(), now.getMonth() + 1)
                    .filter(function(e) {
                        return e.date === Qt.formatDate(now, "yyyy-MM-dd")
                    })
            }

            delegate: L.RowLayout {
                required property var modelData
                width: parent.width
                Text {
                    variant: "body"
                    text: modelData.summary
                    color: Theme.textPrimary
                    L.Layout.fillWidth: true
                    elide: Q.Text.ElideRight
                }
            }
        }

        Text {
            visible: {
                const now = new Date()
                return BxCalendar.eventsFor(now.getFullYear(), now.getMonth() + 1)
                    .filter(function(e) {
                        return e.date === Qt.formatDate(now, "yyyy-MM-dd")
                    }).length === 0
            }
            variant: "caption"
            text: qsTr("No events today")
            color: Theme.textDisabled
        }

        Divider { width: parent.width }

        // Quick actions
        L.RowLayout {
            width: parent.width
            spacing: Theme.space2

            Button {
                text: qsTr("Lock")
                kind: "outlined"
                L.Layout.fillWidth: true
                onClicked: {
                    root.close()
                    BxQuick.suspend()
                }
            }
            Button {
                text: qsTr("Settings")
                kind: "outlined"
                L.Layout.fillWidth: true
                onClicked: {
                    BxApps.launchByName("Settings")
                    root.close()
                }
            }
            Button {
                text: qsTr("Files")
                kind: "outlined"
                L.Layout.fillWidth: true
                onClicked: {
                    BxApps.launchByName("Files")
                    root.close()
                }
            }
        }
    }
}
