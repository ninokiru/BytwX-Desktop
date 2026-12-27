import QtQuick as Q
import QtQuick.Controls as C
import QtQuick.Dialogs as D
import QtQuick.Layouts as L
import QtCore
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Shell root (Phase-3 M3.1/M3.2/M3.3/M3.4 skeleton).
//
// Real functionality: wallpaper from org.bytwx.Settings, XDG app launcher,
// clock, desktop context menu. Window management (M3.4/M3.8) requires the
// compositor integration milestone and is not stubbed here (dev rule 8).
Window {
    id: shellRoot

    visible: true
    visibility: Window.Maximized
    title: qsTr("BytwX")
    color: Theme.background

    // Theme engine wiring (M2.9): org.bytwx.Settings theme.* → tokens.
    // Host-side binding per BytwX.Core docs; system mode uses the host-reported
    // preference (color-scheme portal wiring lands with M4.7 portals).
    Binding {
        target: Theme
        property: "mode"
        value: {
            const v = BxSettings.values["theme.mode"]
            return v === undefined ? "system" : String(v)
        }
    }
    Binding {
        target: Theme
        property: "accentName"
        value: {
            const v = BxSettings.values["theme.accent"]
            return v === undefined ? "teal" : String(v)
        }
    }
    Binding {
        target: Theme
        property: "density"
        value: {
            const v = BxSettings.values["theme.density"]
            return v === undefined ? "compact" : String(v)
        }
    }
    Binding {
        target: Theme
        property: "reducedMotion"
        value: {
            const v = BxSettings.values["theme.reducedMotion"]
            return v === undefined ? false : v === true || v === "true"
        }
    }
    Binding {
        target: Theme
        property: "highContrast"
        value: {
            const v = BxSettings.values["theme.highContrast"]
            return v === undefined ? false : v === true || v === "true"
        }
    }

    // Read through the `values` map so the binding re-evaluates on change.
    // Fallback: bundled default wallpaper (assets/wallpaper.png).
    readonly property string wallpaper: {
        const v = BxSettings.values["personalization.wallpaper"]
        return v === undefined || String(v) === ""
               ? Qt.resolvedUrl("wallpaper.png") : String(v)
    }

    // Desktop surface (M3.2)
    Image {
        id: wallpaperImage
        anchors.fill: parent
        source: shellRoot.wallpaper
        fillMode: Image.PreserveAspectCrop
    }

    Q.MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onClicked: (mouse) => {
            if (mouse.button === Qt.RightButton) {
                desktopMenu.popup()
            }
        }
    }

    Menu {
        id: desktopMenu

        Q.ListModel {
            id: desktopMenuModel
            ListElement { label: "Change Wallpaper…"; iconName: "act-edit" }
            ListElement { separator: true }
            ListElement { label: "About BytwX"; iconName: "st-info" }
        }
        model: desktopMenuModel

        onActivated: (index) => {
            const item = desktopMenuModel.get(index)
            if (item.label === "Change Wallpaper…") {
                wallpaperDialog.open()
            } else if (item.label === "About BytwX") {
                aboutDialog.open()
            }
        }
    }

    D.FileDialog {
        id: wallpaperDialog
        title: qsTr("Choose wallpaper")
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.webp)")]
        onAccepted: {
            BxSettings.setValue("personalization.wallpaper", selectedFile.toString())
        }
    }

    Dialog {
        id: aboutDialog
        title: qsTr("About BytwX")
        standardButtons: C.Dialog.Close
        width: 360

        Q.Column {
            spacing: Theme.space2
            anchors.fill: parent

            Image {
                source: Qt.resolvedUrl("logo.png")
                width: 64
                height: 64
                fillMode: Image.PreserveAspectFit
            }
            Text {
                variant: "heading2"
                text: "BytwX Desktop Environment"
                color: Theme.textPrimary
            }
            Text {
                variant: "body"
                text: "Independent Linux desktop environment.\nDesign System v0.0.3 · Platform Core v0.0.1"
                color: Theme.textSecondary
            }
        }
    }

    // Panel (M3.3) — bottom bar: launcher button, running section (pending
    // compositor API), clock with calendar flyout pending (M1.2 §3).
    Surface {
        id: panel
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Theme.panelHeight
        elevation: 0
        bordered: true

        Q.Row {
            anchors.fill: parent
            anchors.leftMargin: Theme.space3
            spacing: Theme.space2

            Button {
                id: launcherButton
                text: qsTr("Apps")
                kind: launcherPanel.visible ? "filled" : "ghost"
                anchors.verticalCenter: parent.verticalCenter
                onClicked: {
                    if (launcherPanel.visible) {
                        launcherPanel.close()
                    } else {
                        // Panel sits at the screen bottom — open upward.
                        launcherPanel.openAbove(launcherButton)
                    }
                }
            }

            L.Item { Layout.fillWidth: true }

            Text {
                id: clock
                variant: "bodyStrong"
                anchors.verticalCenter: parent.verticalCenter
                rightPadding: Theme.space4
                color: Theme.textPrimary

                text: {
                    const now = new Date()
                    const hh = String(now.getHours()).padStart(2, "0")
                    const mm = String(now.getMinutes()).padStart(2, "0")
                    return hh + ":" + mm
                }

                Timer {
                    interval: 1000
                    running: true
                    repeat: true
                    triggeredOnStart: true
                    onTriggered: clock.text = {
                        const now = new Date()
                        const hh = String(now.getHours()).padStart(2, "0")
                        const mm = String(now.getMinutes()).padStart(2, "0")
                        return hh + ":" + mm
                    }
                }
            }
        }
    }

    // Application launcher (M3.4) — real XDG index via BxApps.
    Popover {
        id: launcherPanel
        width: 520
        height: 420
        closePolicy: C.Popup.CloseOnEscape | C.Popup.CloseOnPressOutside

        contentItem: Q.Column {
            spacing: Theme.space3

            SearchField {
                id: appSearch
                width: parent.width
                placeholderText: qsTr("Search applications…")
                onTextChanged: appsGrid.filter = text
            }

            Q.GridView {
                id: appsGrid
                width: parent.width
                height: parent.height - appSearch.height - Theme.space3
                clip: true

                property string filter: ""

                cellWidth: width / 4
                cellHeight: 88

                model: appProxy

                SortFilterProxyModel {
                    id: appProxy
                    sourceModel: BxApps
                    filterRoleName: "name"
                    filterString: "*" + appsGrid.filter + "*"
                    filterSyntax: SortFilterProxyModel.Wildcard
                    filterCaseSensitivity: Qt.CaseInsensitive
                }

                delegate: Q.ItemDelegate {
                    width: appsGrid.cellWidth
                    height: appsGrid.cellHeight

                    contentItem: Q.Column {
                        spacing: Theme.space1
                        // Real freedesktop theme icon lookup (M2.6) via
                        // image://bytwx-icons/<desktop-entry icon>.
                        Image {
                            source: icon && icon !== ""
                                    ? "image://bytwx-icons/" + icon : ""
                            sourceSize: Qt.size(32, 32)
                            width: 32
                            height: 32
                            fillMode: Image.PreserveAspectFit
                            anchors.horizontalCenter: parent.horizontalCenter
                        }
                        Text {
                            variant: "caption"
                            text: name
                            width: parent.width
                            horizontalAlignment: Q.Text.AlignHCenter
                            elide: Q.Text.ElideRight
                            color: Theme.textPrimary
                        }
                    }

                    onClicked: {
                        BxApps.launch(index)
                        launcherPanel.close()
                    }
                }
            }

            Text {
                visible: appsGrid.count === 0
                variant: "body"
                text: BxSettings.connected
                      ? qsTr("No applications match.")
                      : qsTr("Settings daemon offline — launcher works, preferences unavailable.")
                color: Theme.textSecondary
            }
        }
    }
}
