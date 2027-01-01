import QtQuick as Q
import QtQuick.Controls as C
import QtQuick.Dialogs as D
import QtQuick.Layouts as L
import BytwX.ProxyModels
import QtCore
import BytwX.Core
import BytwX.Primitives
import BytwX.Controls

// BytwX Shell root (Phase-3 M3.1–M3.4, M3.6, M3.7, M3.10).
//
// Real: wallpaper + desktop icons (~/Desktop), panel with launcher/quick
// settings/notifications/tray/clock+calendar, launcher with tabs + keyboard,
// panel position/height from settings, FDO notifications with banners + DND,
// SNI tray. Window management (M3.5/M3.8) requires the compositor
// integration milestone — decision doc: Phase-3/compositor-decision.md.
Q.Window {
    id: shellRoot

    visible: true
    visibility: Q.Window.Maximized
    title: qsTr("BytwX")
    color: Theme.background

    // Theme engine wiring (M2.9): org.bytwx.Settings theme.* → tokens.
    Q.Binding {
        target: Theme
        property: "mode"
        value: {
            const v = BxSettings.values["theme.mode"]
            return v === undefined ? "system" : String(v)
        }
    }
    Q.Binding {
        target: Theme
        property: "accentName"
        value: {
            const v = BxSettings.values["theme.accent"]
            return v === undefined ? "teal" : String(v)
        }
    }
    Q.Binding {
        target: Theme
        property: "density"
        value: {
            const v = BxSettings.values["theme.density"]
            return v === undefined ? "compact" : String(v)
        }
    }
    Q.Binding {
        target: Theme
        property: "reducedMotion"
        value: {
            const v = BxSettings.values["theme.reducedMotion"]
            return v === undefined ? false : v === true || v === "true"
        }
    }
    Q.Binding {
        target: Theme
        property: "highContrast"
        value: {
            const v = BxSettings.values["theme.highContrast"]
            return v === undefined ? false : v === true || v === "true"
        }
    }

    // ---- M3.10 shell customization keys ----
    readonly property string wallpaper: {
        const v = BxSettings.values["personalization.wallpaper"]
        return v === undefined || String(v) === ""
               ? Qt.resolvedUrl("wallpaper.png") : String(v)
    }
    readonly property string panelPosition: {
        const v = BxSettings.values["panel.position"]
        return v === undefined ? "bottom" : String(v)
    }
    readonly property int panelHeight: {
        const v = BxSettings.values["panel.height"]
        return v === undefined ? Theme.panelHeight : parseInt(v) || Theme.panelHeight
    }
    readonly property bool desktopIconsVisible: {
        const v = BxSettings.values["desktop.iconsVisible"]
        return v === undefined ? true : v === true || v === "true"
    }
    readonly property var pinnedApps: {
        try { const v = BxSettings.values["panel.pinnedApps"]; return v === undefined ? ["Settings","Files","Terminal"] : JSON.parse(String(v)) } catch(e) { return ["Settings","Files","Terminal"] }
    }
    readonly property var favoriteApps: {
        try { const v = BxSettings.values["launcher.favorites"]; return v === undefined ? [] : JSON.parse(String(v)) } catch(e) { return [] }
    }
    readonly property var recentApps: {
        try { const v = BxSettings.values["launcher.recent"]; return v === undefined ? [] : JSON.parse(String(v)) } catch(e) { return [] }
    }
    property string launcherTab: "all"

    function toggleFavorite(name) {
        const favs = favoriteApps.slice()
        const idx = favs.indexOf(name)
        if (idx >= 0) favs.splice(idx, 1)
        else favs.push(name)
        BxSettings.setValue("launcher.favorites", JSON.stringify(favs))
    }

    function recordLaunch(name) {
        const recent = recentApps.filter(function (n) { return n !== name })
        recent.unshift(name)
        BxSettings.setValue("launcher.recent", JSON.stringify(recent.slice(0, 8)))
    }

    // ---- Desktop surface (M3.2) ----
    Q.Image {
        anchors.fill: parent
        source: shellRoot.wallpaper
        fillMode: Q.Image.PreserveAspectCrop
    }

    Q.GridView {
        id: desktopIcons
        visible: shellRoot.desktopIconsVisible
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.bottom: panel.top
        anchors.margins: Theme.space4
        cellWidth: 96
        cellHeight: 96
        model: BxDesktopIcons
        clip: true

        delegate: C.ItemDelegate {
            id: desktopIconCell
            width: desktopIcons.cellWidth
            height: desktopIcons.cellHeight

            contentItem: Q.Column {
                spacing: Theme.space1
                Q.Image {
                    source: icon && icon !== "" ? "image://bytwx-icons/" + icon : ""
                    sourceSize: Qt.size(32, 32)
                    width: 32; height: 32
                    fillMode: Q.Image.PreserveAspectFit
                    anchors.horizontalCenter: parent.horizontalCenter
                }
                Text {
                    variant: "captionSmall"
                    text: name
                    width: parent.width
                    horizontalAlignment: Q.Text.AlignHCenter
                    elide: Q.Text.ElideRight
                    color: Theme.textPrimary
                    style: Q.Text.Outline
                    styleColor: Qt.rgba(0, 0, 0, 0.5)
                }
            }

            onClicked: (mouse) => {
                desktopIcons.currentIndex = index
                if (mouse.button === Qt.RightButton) desktopIconMenu.popup()
            }
            onDoubleClicked: BxDesktopIcons.open(index)
        }
    }

    Q.MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onClicked: (mouse) => {
            if (mouse.button === Qt.RightButton) desktopMenu.popup()
        }
    }

    C.Menu {
        id: desktopMenu

        Q.ListModel {
            id: desktopMenuModel
            Q.ListElement { label: "Change Wallpaper…"; iconName: "act-edit" }
            Q.ListElement { label: "Open Terminal"; iconName: "app-terminal" }
            Q.ListElement { separator: true }
            Q.ListElement { label: "About BytwX"; iconName: "st-info" }
        }
        model: desktopMenuModel

        onActivated: (index) => {
            const label = desktopMenuModel.get(index).label
            if (label === "Change Wallpaper…") wallpaperDialog.open()
            else if (label === "Open Terminal") BxApps.launchByName("Terminal")
            else if (label === "About BytwX") aboutDialog.open()
        }
    }

    C.Menu {
        id: desktopIconMenu
        Q.ListModel {
            id: desktopIconMenuModel
            Q.ListElement { label: "Open"; iconName: "act-open" }
        }
        model: desktopIconMenuModel
        onActivated: BxDesktopIcons.open(desktopIcons.currentIndex)
    }

    D.FileDialog {
        id: wallpaperDialog
        title: qsTr("Choose wallpaper")
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.webp)")]
        onAccepted: BxSettings.setValue("personalization.wallpaper", selectedFile.toString())
    }

    C.Dialog {
        id: aboutDialog
        title: qsTr("About BytwX")
        standardButtons: C.Dialog.Close
        width: 360

        Q.Column {
            spacing: Theme.space2
            anchors.fill: parent

            Q.Image {
                source: Qt.resolvedUrl("logo.png")
                width: 64; height: 64
                fillMode: Q.Image.PreserveAspectFit
            }
            Text {
                variant: "heading2"
                text: "BytwX Desktop Environment"
                color: Theme.textPrimary
            }
            Text {
                variant: "body"
                text: "Independent Linux desktop environment.\nDesign System v0.1.0 · Platform Core v0.1.0"
                color: Theme.textSecondary
            }
        }
    }

    // ---- Panel (M3.3) — position/height from settings (M3.10) ----
    Surface {
        id: panel
        anchors.left: parent.left
        anchors.right: parent.right
        height: shellRoot.panelHeight
        anchors.bottom: shellRoot.panelPosition !== "top" ? parent.bottom : undefined
        anchors.top: shellRoot.panelPosition === "top" ? parent.top : undefined
        elevation: 0
        bordered: true

        Q.Row {
            anchors.fill: parent
            anchors.leftMargin: Theme.space3
            spacing: Theme.space2

            C.Button {
                id: launcherButton
                text: qsTr("Apps")
                kind: launcherPanel.visible ? "filled" : "ghost"
                anchors.verticalCenter: parent.verticalCenter
                onClicked: launcherPanel.visible ? launcherPanel.close()
                                                 : launcherPanel.openAbove(launcherButton)
            }

            // Pinned apps (M3.3) — real launches; pins in settings.
            Q.Repeater {
                model: shellRoot.pinnedApps

                delegate: C.ItemDelegate {
                    id: pinnedButton
                    required property string modelData
                    width: 36
                    height: 36
                    anchors.verticalCenter: parent ? parent.verticalCenter : undefined

                    contentItem: Q.Image {
                        source: "image://bytwx-icons/" + pinnedButton.modelData.toLowerCase()
                        sourceSize: Qt.size(22, 22)
                        fillMode: Q.Image.PreserveAspectFit
                    }
                    background: Q.Rectangle {
                        radius: Theme.radiusSm
                        color: pinnedButton.hovered ? Theme.interactiveHover : "transparent"
                    }
                    onClicked: {
                        BxApps.launchByName(pinnedButton.modelData)
                        shellRoot.recordLaunch(pinnedButton.modelData)
                    }
                    C.ToolTip.visible: pinnedButton.hovered
                    C.ToolTip.text: pinnedButton.modelData
                }
            }

            // Running apps (M4-Labwc) — REAL windows via foreign-toplevel.
            Q.Row {
                spacing: Theme.space1
                anchors.verticalCenter: parent.verticalCenter
                visible: BxToplevels.available

                Q.Repeater {
                    model: BxToplevels.model

                    delegate: C.ItemDelegate {
                        id: runningButton
                        required property string title
                        required property string appId
                        required property bool activated
                        required property int index
                        width: 36
                        height: 36
                        anchors.verticalCenter: parent ? parent.verticalCenter : undefined

                        contentItem: Q.Item {
                            Q.Image {
                                source: runningButton.appId !== ""
                                        ? "image://bytwx-icons/" + runningButton.appId : ""
                                sourceSize: Qt.size(20, 20)
                                fillMode: Q.Image.PreserveAspectFit
                                anchors.centerIn: parent
                            }
                            // Running/active indicator dot (M3.3).
                            Q.Rectangle {
                                width: 4; height: 4
                                radius: 2
                                color: runningButton.activated ? Theme.accent : Theme.textDisabled
                                anchors.bottom: parent.bottom
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                        }
                        background: Q.Rectangle {
                            radius: Theme.radiusSm
                            color: runningButton.activated
                                   ? Theme.accentMuted
                                   : (runningButton.hovered ? Theme.interactiveHover : "transparent")
                        }
                        onClicked: BxToplevels.activate(runningButton.index)
                        C.ToolTip.visible: runningButton.hovered
                        C.ToolTip.text: runningButton.title || runningButton.appId
                    }
                }
            }

            // Smart Capsule (Phase 3) — compact live status pill
            SmartCapsule {
                L.Layout.alignment: Qt.AlignVCenter
                onClicked: homeCenter.visible ? homeCenter.close()
                                              : homeCenter.openAbove(quickSettingsButton)
            }

            Q.Item { L.Layout.fillWidth: true }

            // System tray (M3.3) — SNI items, activate on click.
            Q.Row {
                spacing: Theme.space1
                anchors.verticalCenter: parent.verticalCenter
                visible: BxTray.count > 0

                Q.Repeater {
                    model: BxTray

                    delegate: C.ItemDelegate {
                        id: trayItem
                        required property string title
                        required property string iconName
                        required property string service
                        required property int index
                        width: 28
                        height: 28
                        anchors.verticalCenter: parent ? parent.verticalCenter : undefined

                        contentItem: Icon {
                            name: trayItem.iconName !== "" ? trayItem.iconName : "st-info"
                            size: 16
                            color: Theme.textPrimary
                            anchors.centerIn: parent
                        }
                        background: Q.Rectangle {
                            radius: Theme.radiusSm
                            color: trayItem.hovered ? Theme.interactiveHover : "transparent"
                        }
                        onClicked: BxTray.activate(trayItem.index)
                        C.ToolTip.visible: trayItem.hovered
                        C.ToolTip.text: trayItem.title || trayItem.service
                    }
                }
            }

            // Quick settings button (M3.6).
            C.ItemDelegate {
                id: quickSettingsButton
                anchors.verticalCenter: parent.verticalCenter
                width: 32; height: 32
                contentItem: Icon {
                    name: "set-power"
                    size: 16
                    color: Theme.textPrimary
                    anchors.centerIn: parent
                }
                background: Q.Rectangle {
                    radius: Theme.radiusSm
                    color: quickSettingsPanel.visible
                           ? Theme.interactivePress
                           : (quickSettingsButton.hovered ? Theme.interactiveHover : "transparent")
                }
                onClicked: quickSettingsPanel.visible
                           ? quickSettingsPanel.close()
                           : quickSettingsPanel.openAbove(quickSettingsButton)
            }

            // Notification bell (M3.7) with unread badge.
            C.ItemDelegate {
                id: notifButton
                anchors.verticalCenter: parent.verticalCenter
                width: 32; height: 32
                contentItem: Q.Item {
                    Icon {
                        name: "sys-notification"
                        size: 16
                        color: Theme.textPrimary
                        anchors.centerIn: parent
                    }
                    Q.Rectangle {
                        visible: notificationPanel.unread > 0
                        width: 14; height: 14
                        radius: Theme.radiusFull
                        color: Theme.error
                        anchors.top: parent.top
                        anchors.right: parent.right
                        Text {
                            anchors.centerIn: parent
                            variant: "captionSmall"
                            text: notificationPanel.unread
                            color: Theme.textOnAccent
                        }
                    }
                }
                background: Q.Rectangle {
                    radius: Theme.radiusSm
                    color: notificationPanel.visible
                           ? Theme.interactivePress
                           : (notifButton.hovered ? Theme.interactiveHover : "transparent")
                }
                onClicked: notificationPanel.visible
                           ? notificationPanel.close()
                           : notificationPanel.openAbove(notifButton)
            }

            // Clock + calendar flyout (M3.3 / M1.2 §3).
            Text {
                id: clock
                variant: "bodyStrong"
                anchors.verticalCenter: parent.verticalCenter
                rightPadding: Theme.space4
                color: Theme.textPrimary

                text: Qt.formatDateTime(new Date(), "HH:mm")

                Q.MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: calendarPanel.visible ? calendarPanel.close()
                                                     : calendarPanel.openAbove(clock)
                }

                Q.Timer {
                    interval: 1000
                    running: true
                    repeat: true
                    triggeredOnStart: true
                    // Qt.formatDateTime: qmlcachegen (--bare, Qt 6.10) rejects
                    // padStart-style string calls in bindings (verified CI).
                    onTriggered: clock.text = Qt.formatDateTime(new Date(), "HH:mm")
                }
            }
        }
    }

    // ---- Launcher (M3.4) — tabs, favorites, recent, keyboard ----
    Popover {
        id: launcherPanel
        width: 560
        height: 460
        closePolicy: C.Popup.CloseOnEscape | C.Popup.CloseOnPressOutside

        contentItem: Q.Column {
            spacing: Theme.space3

            SearchField {
                id: appSearch
                width: parent.width
                placeholderText: qsTr("Search…")
                onTextChanged: {
                    appsGrid.filter = text
                    unifiedResults.results = BxSearch.search(text)
                }
            }

            L.RowLayout {
                width: parent.width
                C.Button { text: qsTr("All"); kind: shellRoot.launcherTab === "all" ? "filled" : "ghost"
                         onClicked: shellRoot.launcherTab = "all" }
                C.Button { text: qsTr("Favorites"); kind: shellRoot.launcherTab === "favorites" ? "filled" : "ghost"
                         onClicked: shellRoot.launcherTab = "favorites" }
                C.Button { text: qsTr("Recent"); kind: shellRoot.launcherTab === "recent" ? "filled" : "ghost"
                         onClicked: shellRoot.launcherTab = "recent" }
                Q.Item { L.Layout.fillWidth: true }
            }

            // Unified results (M3.9): apps > settings pages > files.
            Q.ListView {
                id: unifiedResults
                width: parent.width
                height: 180
                visible: appsGrid.filter !== "" && results.length > 0
                clip: true
                spacing: Theme.space1

                property var results: []

                delegate: C.ItemDelegate {
                    id: resultRow
                    required property int index
                    required property var modelData
                    width: unifiedResults.width
                    height: 40

                    background: Q.Rectangle {
                        radius: Theme.radiusSm
                        color: resultRow.hovered ? Theme.interactiveHover : "transparent"
                    }
                    contentItem: L.RowLayout {
                        spacing: Theme.space2
                        Icon {
                            name: resultRow.modelData.type === "app" ? "app-files"
                                : resultRow.modelData.type === "settings" ? "app-settings"
                                : "file-doc"
                            size: 16
                            color: Theme.textSecondary
                        }
                        Text {
                            variant: "body"
                            text: resultRow.modelData.title
                            color: Theme.textPrimary
                            L.Layout.fillWidth: true
                            elide: Q.Text.ElideRight
                        }
                        Text {
                            variant: "captionSmall"
                            text: resultRow.modelData.subtitle
                            color: Theme.textDisabled
                        }
                    }
                    onClicked: {
                        const r = resultRow.modelData
                        if (r.type === "app") {
                            BxApps.launchByName(r.action)
                            shellRoot.recordLaunch(r.action)
                        } else if (r.type === "settings") {
                            BxApps.launchByName("Settings")
                        } else {
                            BxSearch.openPath(r.action)
                        }
                        launcherPanel.close()
                    }
                }
            }

            Q.GridView {
                id: appsGrid
                width: parent.width
                height: parent.height - appSearch.height - 60 - (unifiedResults.visible ? unifiedResults.height : 0)
                clip: true
                focus: true
                keyNavigationWraps: true

                property string filter: ""

                cellWidth: width / 4
                cellHeight: 88

                model: appProxy

                Q.Keys.onReturnPressed: {
                    if (currentIndex >= 0) {
                        const name = appProxy.data(appProxy.index(currentIndex, 0), "name")
                        if (name !== undefined && name !== "") {
                            BxApps.launchByName(String(name))
                            shellRoot.recordLaunch(String(name))
                            launcherPanel.close()
                        }
                    }
                }

                SortFilterProxyModel {
                    id: appProxy
                    sourceModel: BxApps
                    filterRoleName: "name"
                    filterString: "*" + appsGrid.filter + "*"
                    filterSyntax: SortFilterProxyModel.Wildcard
                    filterCaseSensitivity: Qt.CaseInsensitive
                }

                delegate: C.ItemDelegate {
                    id: appCell
                    width: appsGrid.cellWidth
                    height: appsGrid.cellHeight

                    contentItem: Q.Column {
                        spacing: Theme.space1
                        Q.Image {
                            source: icon && icon !== ""
                                    ? "image://bytwx-icons/" + icon : ""
                            sourceSize: Qt.size(32, 32)
                            width: 32; height: 32
                            fillMode: Q.Image.PreserveAspectFit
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

                    onClicked: (mouse) => {
                        if (mouse.button === Qt.RightButton) {
                            appsGrid.currentIndex = index
                            launcherAppMenu.popup()
                        } else {
                            BxApps.launch(index)
                            shellRoot.recordLaunch(name)
                            launcherPanel.close()
                        }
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

    C.Menu {
        id: launcherAppMenu
        Q.ListModel {
            id: launcherAppMenuModel
            Q.ListElement { label: "Pin/Unpin favorite"; iconName: "act-edit" }
        }
        model: launcherAppMenuModel
        onActivated: shellRoot.toggleFavorite(
            String(appProxy.data(appProxy.index(appsGrid.currentIndex, 0), "name") || ""))
    }

    // ---- Flyouts ----
    QuickSettingsPanel {
        id: quickSettingsPanel
    }

    NotificationPanel {
        id: notificationPanel
    }

    HomeCenter {
        id: homeCenter
    }

    // Calendar flyout (M3.3) — real month grid; agenda needs a calendar
    // source (planned, not faked).
    Popover {
        id: calendarPanel
        width: 300
        height: 350

        property date shown: new Date()

        contentItem: Q.Column {
            spacing: Theme.space2

            L.RowLayout {
                width: parent.width
                C.Button { text: "←"; kind: "ghost"
                         onClicked: calendarPanel.shown = new Date(calendarPanel.shown.getFullYear(), calendarPanel.shown.getMonth() - 1, 1) }
                Text {
                    variant: "bodyStrong"
                    L.Layout.fillWidth: true
                    horizontalAlignment: Q.Text.AlignHCenter
                    text: calendarPanel.shown.toLocaleDateString(Qt.locale(), "MMMM yyyy")
                    color: Theme.textPrimary
                }
                C.Button { text: "→"; kind: "ghost"
                         onClicked: calendarPanel.shown = new Date(calendarPanel.shown.getFullYear(), calendarPanel.shown.getMonth() + 1, 1) }
            }

            Q.Grid {
                columns: 7
                columnSpacing: 2
                rowSpacing: 2
                anchors.horizontalCenter: parent.horizontalCenter

                Q.Repeater {
                    model: ["M", "T", "W", "T", "F", "S", "S"]
                    delegate: Text {
                        required property string modelData
                        variant: "label"
                        text: modelData
                        color: Theme.textDisabled
                        width: 38; height: 24
                        horizontalAlignment: Q.Text.AlignHCenter
                        verticalAlignment: Q.Text.AlignVCenter
                    }
                }

                Q.Repeater {
                    model: {
                        const first = new Date(calendarPanel.shown.getFullYear(),
                                               calendarPanel.shown.getMonth(), 1)
                        const daysInMonth = new Date(calendarPanel.shown.getFullYear(),
                                                     calendarPanel.shown.getMonth() + 1, 0).getDate()
                        let offset = first.getDay() - 1
                        if (offset < 0) offset = 6
                        const cells = []
                        for (let i = 0; i < offset; ++i) cells.push(0)
                        for (let d = 1; d <= daysInMonth; ++d) cells.push(d)
                        return cells
                    }

                    delegate: Q.Rectangle {
                        id: dayCell
                        required property int modelData
                        readonly property bool isToday: {
                            const now = new Date()
                            return modelData === now.getDate()
                                   && calendarPanel.shown.getMonth() === now.getMonth()
                                   && calendarPanel.shown.getFullYear() === now.getFullYear()
                        }
                        width: 38; height: 30
                        radius: Theme.radiusFull
                        color: isToday ? Theme.accent : "transparent"

                        Text {
                            anchors.centerIn: parent
                            variant: dayCell.isToday ? "bodyStrong" : "body"
                            text: dayCell.modelData === 0 ? "" : String(dayCell.modelData)
                            color: dayCell.isToday ? Theme.textOnAccent : Theme.textPrimary
                        }
                    }
                }
            }

            Q.Repeater {
                model: BxCalendar.eventsFor(calendarPanel.shown.getFullYear(),
                                            calendarPanel.shown.getMonth() + 1)

                delegate: L.RowLayout {
                    required property var modelData
                    width: parent.width
                    Text {
                        variant: "captionSmall"
                        text: modelData.date.slice(-2)
                        color: Theme.accent
                        L.Layout.preferredWidth: 24
                    }
                    Text {
                        variant: "caption"
                        text: modelData.summary
                        color: Theme.textPrimary
                        elide: Q.Text.ElideRight
                        L.Layout.fillWidth: true
                    }
                }
            }

            Text {
                variant: "captionSmall"
                visible: BxCalendar.eventsFor(calendarPanel.shown.getFullYear(),
                                              calendarPanel.shown.getMonth() + 1).length === 0
                text: BxCalendar.loaded ? qsTr("No events this month")
                                        : qsTr("Set a calendar file in Settings")
                color: Theme.textDisabled
            }
        }
    }

    // ---- Overview (M3.5) — foreign-toplevel data, no fake thumbnails ----
    OverviewPanel {
        id: overview
        anchors.fill: parent
        model: BxToplevels.model
        available: BxToplevels.available
        z: 899

        onWindowActivated: (index) => {
            BxToplevels.activate(index)
            overview.hide()
        }
        onWindowClosed: (index) => BxToplevels.close(index)
        onDismissed: overview.hide()
    }

    // ---- Window switcher (M4-Labwc) — real foreign-toplevel windows ----
    Q.Item {
        id: switcher
        anchors.fill: parent
        visible: false
        z: 900

        property int selectedIndex: 0

        function show() {
            if (!BxToplevels.available) return // fail-closed: no protocol, no switcher
            selectedIndex = 0
            visible = true
            commitTimer.restart()
        }

        function advance() {
            if (!visible) { show(); return }
            const total = BxToplevels.model.count
            if (total > 0) selectedIndex = (selectedIndex + 1) % total
            commitTimer.restart()
        }

        function commit() {
            if (visible && BxToplevels.model.count > 0) {
                BxToplevels.activate(selectedIndex)
            }
            visible = false
        }

        Q.Timer {
            id: commitTimer
            interval: 1500
            onTriggered: switcher.commit()
        }

        Surface {
            anchors.centerIn: parent
            width: Math.min(720, parent.width - Theme.space8)
            height: 120
            radius: Theme.radiusLg
            elevation: 3
            color: Theme.surfaceOverlay

            Q.Row {
                anchors.centerIn: parent
                spacing: Theme.space3

                Q.Repeater {
                    model: BxToplevels.model

                    delegate: Q.Rectangle {
                        id: switcherCard
                        required property string title
                        required property string appId
                        required property int index
                        width: 84
                        height: 96
                        radius: Theme.radiusMd
                        color: switcher.visible && switcher.selectedIndex === index
                               ? Theme.accentMuted : "transparent"
                        border.width: switcher.visible && switcher.selectedIndex === index ? 1 : 0
                        border.color: Theme.accent

                        Q.Column {
                            anchors.centerIn: parent
                            spacing: Theme.space1
                            Q.Image {
                                source: switcherCard.appId !== ""
                                        ? "image://bytwx-icons/" + switcherCard.appId : ""
                                sourceSize: Qt.size(28, 28)
                                width: 28; height: 28
                                fillMode: Q.Image.PreserveAspectFit
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                            Text {
                                variant: "captionSmall"
                                text: switcherCard.title
                                width: switcherCard.width - Theme.space2
                                horizontalAlignment: Q.Text.AlignHCenter
                                elide: Q.Text.ElideRight
                                color: Theme.textPrimary
                            }
                        }
                    }
                }

                Text {
                    visible: BxToplevels.model.count === 0
                    variant: "body"
                    text: qsTr("No open windows")
                    color: Theme.textSecondary
                }
            }
        }
    }

    // ---- Notification banner (M3.7) — top center, honors DND ----
    Toast {
        id: banner
        timeoutMs: 5000
        x: (shellRoot.width - width) / 2
        y: 64
    }

    Q.Component.onCompleted: {
        // Connect ONCE — repeated connects inside the handler stack up.
        banner.actionClicked.connect(function () {
            notificationPanel.openAbove(notifButton)
        })
        // Restore persisted history (M3.7 persistence).
        notificationPanel.history = BxNotifications.loadHistory()
        notificationPanel.historyChanged.connect(function () {
            BxNotifications.saveHistory(notificationPanel.history.slice(0, 50))
        })
        // labwc keybinds arrive over D-Bus (M4-Labwc).
        BxShellService.switcherRequested.connect(function () { switcher.show() })
        BxShellService.nextWindowRequested.connect(function () { switcher.advance() })
        BxShellService.overviewRequested.connect(function () { overview.toggle() })
        BxShellService.overviewDismissed.connect(function () { overview.hide() })
        BxNotifications.notificationArrived.connect(function (id, appName, summary, body, actions) {
            notificationPanel.push(id, appName, summary, body, actions)
            if (!BxQuick.doNotDisturb) {
                banner.show(summary !== "" ? summary : appName, body !== "" ? qsTr("View") : "")
            }
        })
        // Calendar source from settings (M3.3).
        const ics = BxSettings.values["calendar.icsPath"]
        if (ics !== undefined && String(ics) !== "") {
            BxCalendar.icsPath = String(ics)
        }

        // Keyboard shortcuts (Phase 3).
        BxKeyboard.launcherRequested.connect(function () { launcher.toggle() })
        BxKeyboard.filesRequested.connect(function () { BxApps.launchByName("Files") })
        BxKeyboard.terminalRequested.connect(function () { BxApps.launchByName("Terminal") })
        BxKeyboard.lockScreenRequested.connect(function () {
            // TODO: Trigger logind Lock via D-Bus (for now, just show lock screen)
            lockScreen.locked = true
        })
        BxKeyboard.appLaunchRequested.connect(function (index) {
            // Launch pinned app by index (from favorites/pinned list)
            const pinned = BxSettings.values["shell.pinnedApps"] || []
            if (index < pinned.length) {
                BxApps.launchByName(pinned[index])
            }
        })

        // Layer-shell: dock panel as compositor layer surface (M3.1/Phase 2).
        if (BxLayerShell.available) {
            // Anchor bits: top=1, bottom=2, left=4, right=8
            // bottom|left|right = 6 → full-width bar at bottom edge
            BxLayerShell.attachLayerSurface(
                shellRoot, "bottom", 14,
                shellRoot.panelHeight, "bytwx-panel")
            console.log("LayerShell: panel attached as layer surface")
        } else {
            console.log("LayerShell: not available — panel stays as regular window")
        }
    }

    // ---- Lock Screen (Phase 3) — shown on session lock ----
    LockScreen {
        id: lockScreen
        locked: BxShellService.sessionLocked
    }
}
