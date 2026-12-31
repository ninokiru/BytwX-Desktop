import QtQuick as Q
import QtQuick.Layouts as L
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// Notification Center panel (M3.7) — history list, actions, clear all.
// History is QML state fed by BxNotifications (FDO server in the shell);
// per-session persistence is planned, banners honor DND.
Popover {
    id: root

    width: 400
    height: 480

    property var history: []
    readonly property int unread: history.length

    function push(id, appName, summary, body, actions) {
        history = [{ "id": id, "appName": appName, "summary": summary,
                     "body": body, "actions": actions }].concat(history)
    }

    function removeById(id) {
        history = history.filter(function (n) { return n.id !== id })
    }

    function clearAll() {
        for (let i = 0; i < history.length; ++i) {
            BxNotifications.closeNotification(history[i].id)
        }
        history = []
    }

    contentItem: Q.Column {
        spacing: Theme.space3

        L.RowLayout {
            width: parent.width
            Text {
                variant: "heading3"
                text: qsTr("Notifications") + (root.unread > 0 ? " · " + root.unread : "")
                color: Theme.textPrimary
                L.Layout.fillWidth: true
            }
            Button {
                text: qsTr("Clear all")
                kind: "ghost"
                visible: root.unread > 0
                onClicked: root.clearAll()
            }
        }

        Text {
            visible: root.unread === 0
            variant: "body"
            text: qsTr("No notifications")
            color: Theme.textSecondary
        }

        Q.ListView {
            id: list
            width: parent.width
            height: root.height - 90
            spacing: Theme.space2
            clip: true

            model: root.history

            delegate: Surface {
                width: list.width
                height: notifColumn.implicitHeight + Theme.space3 * 2
                radius: Theme.radiusMd
                elevation: 0
                bordered: true

                readonly property var entry: root.history[index]

                L.ColumnLayout {
                    id: notifColumn
                    anchors.fill: parent
                    anchors.margins: Theme.space3
                    spacing: Theme.space1

                    L.RowLayout {
                        L.Layout.fillWidth: true
                        Text {
                            variant: "label"
                            text: entry.appName || qsTr("Application")
                            color: Theme.textSecondary
                            L.Layout.fillWidth: true
                        }
                        Q.MouseArea {
                            width: 18; height: 18
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                BxNotifications.closeNotification(entry.id)
                                root.removeById(entry.id)
                            }
                            Icon {
                                anchors.centerIn: parent
                                name: "nav-close"
                                size: 12
                                color: Theme.textSecondary
                            }
                        }
                    }

                    Text {
                        variant: "bodyStrong"
                        text: entry.summary
                        color: Theme.textPrimary
                        elide: Q.Text.ElideRight
                        L.Layout.fillWidth: true
                    }

                    Text {
                        variant: "caption"
                        text: entry.body
                        color: Theme.textSecondary
                        wrapMode: Q.Text.WordWrap
                        L.Layout.fillWidth: true
                        visible: entry.body !== ""
                    }

                    L.RowLayout {
                        visible: entry.actions.length > 0
                        Q.Repeater {
                            // Action labels are the even-indexed pair members.
                            model: {
                                const labels = []
                                for (let i = 0; i < entry.actions.length; i += 2) {
                                    if (entry.actions[i] !== "default") labels.push(entry.actions[i])
                                }
                                return labels
                            }
                            delegate: Button {
                                required property string modelData
                                text: modelData
                                kind: "outlined"
                                onClicked: {
                                    const keyIndex = entry.actions.indexOf(modelData) + 1
                                    BxNotifications.emitAction(entry.id, entry.actions[keyIndex])
                                    root.removeById(entry.id)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
