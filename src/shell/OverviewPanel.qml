import QtQuick as Q
import QtQuick.Controls as C
import QtQuick.Layouts as L
import BytwX.ProxyModels
import QtCore
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// Window Overview (M3.5, M4-Labwc milestone).
//
// Data source: any QAbstractListModel with the foreign-toplevel roles
// (title/appId/…). Production uses BxToplevels.model; tests use fixtures —
// the component itself is compositor-agnostic (backend boundary).
//
// Honest scope:
// - Cards show app icon + title/appId. No fake thumbnails (compositor
//   preview capture is not part of wlr-foreign-toplevel v3).
// - No virtual-desktop strip: the protocol carries no workspace data.
//   Overview shows windows from all workspaces as one set until a backend
//   (labwc IPC or a newer protocol) exposes per-window workspace.

Q.Item {
    id: root

    // Foreign-toplevel model (or a fixture in tests).
    property var model: null
    // Compositor capability — overview never claims support it lacks.
    property bool available: true

    signal windowActivated(int index)
    signal windowClosed(int index)
    signal dismissed()

    // Visibility: no binding (bindings caused stale state in C++ tests).
    // Initial state set in Component.onCompleted; show()/hide() set visible directly.
    visible: false
    opacity: 0
    Q.Behavior on opacity { Q.NumberAnimation { duration: Theme.durationBase } }

    Q.Component.onCompleted: {
        visible = false
        opacity = 0
    }

    function show() {
        if (!available) return // fail-closed: no backend, no overview
        searchField.text = ""
        visible = true
        opacity = 1
        searchField.forceActiveFocus()
    }

    function hide() {
        visible = false
        opacity = 0
    }

    function toggle() {
        visible ? hide() : show()
    }

    // Escape / backdrop click dismiss; Enter activates current.
    Q.Keys.onEscapePressed: root.hide()
    Q.Keys.onReturnPressed: grid.activateCurrent()

    Q.Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.55)

        Q.MouseArea {
            anchors.fill: parent
            onClicked: root.dismissed()
        }
    }

    Q.Item {
        anchors.fill: parent
        anchors.margins: Theme.space8

        SearchField {
            id: searchField
            objectName: "searchField"
            width: Math.min(420, parent.width)
            anchors.horizontalCenter: parent.horizontalCenter
            placeholderText: qsTr("Filter windows…")
            z: 2
        }

        Q.GridView {
            id: grid

            function activateCurrent() {
                if (currentIndex >= 0) {
                    root.windowActivated(currentIndex)
                }
            }

            anchors.top: searchField.bottom
            anchors.topMargin: Theme.space4
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(880, parent.width)
            height: parent.height - searchField.height - Theme.space6
            clip: true
            focus: true
            cellWidth: width / Math.max(1, Math.floor(width / 200))
            cellHeight: 96

            model: SortFilterProxyModel {
                id: overviewProxy
                sourceModel: root.model
                filterRoleName: "searchText"
                filterString: "*" + searchField.text + "*"
                filterSyntax: SortFilterProxyModel.Wildcard
                filterCaseSensitivity: Qt.CaseInsensitive
            }

            Q.Keys.onReturnPressed: grid.activateCurrent()

            delegate: C.ItemDelegate {
                id: card
                width: grid.cellWidth - Theme.space2
                height: grid.cellHeight - Theme.space2

                background: Surface {
                    elevation: 2
                    radius: Theme.radiusMd
                    bordered: card.hovered
                }

                contentItem: Q.Column {
                    spacing: Theme.space1

                    Q.Row {
                        spacing: Theme.space2
                        anchors.horizontalCenter: parent.horizontalCenter

                        Q.Image {
                            source: appId && appId !== ""
                                    ? "image://bytwx-icons/" + appId : ""
                            sourceSize: Qt.size(28, 28)
                            width: 28; height: 28
                            fillMode: Q.Image.PreserveAspectFit
                        }

                        Text {
                            variant: "captionSmall"
                            text: appId
                            color: Theme.textDisabled
                            elide: Q.Text.ElideRight
                            width: card.width - Theme.space8
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    Text {
                        variant: "body"
                        text: title
                        width: card.width - Theme.space4
                        horizontalAlignment: Q.Text.AlignHCenter
                        elide: Q.Text.ElideRight
                        color: Theme.textPrimary
                    }

                    Button {
                        text: qsTr("Close")
                        kind: "destructive"
                        anchors.horizontalCenter: parent.horizontalCenter
                        onClicked: root.windowClosed(modelSourceIndex(index))
                    }
                }

                // Map through the proxy for the real source index.
                function modelSourceIndex(proxyIndex) {
                    return overviewProxy.mapToSource(grid.model.index(proxyIndex, 0)).row
                }

                onClicked: (mouse) => {
                    if (mouse.button === Qt.LeftButton) {
                        root.windowActivated(
                            overviewProxy.mapToSource(
                                grid.model.index(index, 0)).row)
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                visible: grid.count === 0
                variant: "body"
                text: root.available ? qsTr("No open windows")
                                     : qsTr("Window management unavailable")
                color: Theme.textSecondary
            }
        }

        Text {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            variant: "captionSmall"
            text: qsTr("Enter — switch · Esc — dismiss")
            color: Theme.textDisabled
        }
    }
}
