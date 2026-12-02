import QtQuick
import MacFiles

Window {
    id: window

    width: 980
    height: 640
    minimumWidth: 640
    minimumHeight: 360
    visible: true
    title: qsTr("Files")
    color: Theme.windowBg
    // QML draws under the title bar; macOS still draws its three window buttons.
    flags: Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint

    property bool searchActive: false
    // The native title bar is a little taller than a GNOME header bar; follow
    // it so the window buttons sit on the header's vertical center.
    property real nativeHeaderHeight: 0
    readonly property real headerHeight: Math.max(Theme.headerHeight, nativeHeaderHeight)

    // The sidebar is either full, from just wide enough for the window buttons
    // and Search up to a little past its default width, or compact: icons only.
    // Dragged below the smallest full width it snaps to compact.
    readonly property int sidebarCompactWidth: 48
    readonly property int sidebarMinimum: Math.round((windowButtonsWidth || 78) + 46)
    readonly property int sidebarMaximum: Theme.sidebarWidth + 50
    readonly property bool sidebarCompact: ViewSettings.sidebarWidth > 0 && ViewSettings.sidebarWidth <= sidebarCompactWidth
    readonly property int sidebarWidth: sidebarCompact ? sidebarCompactWidth
        : Math.max(sidebarMinimum, Math.min(sidebarMaximum, ViewSettings.sidebarWidth || Theme.sidebarWidth))
    // In compact mode the window buttons and Search form a strip over the header's start.
    readonly property real compactHeaderWidth: Math.max(sidebarCompactWidth,
        (visibility === Window.FullScreen ? 0 : windowButtonsWidth || 78) + 46)

    function resizeSidebar(target) {
        ViewSettings.sidebarWidth = target < (sidebarMinimum + sidebarCompactWidth) / 2
            ? sidebarCompactWidth : Math.max(sidebarMinimum, Math.min(sidebarMaximum, target))
    }

    // Not there in full screen, where macOS hides the buttons.
    property real windowButtonsWidth: 0

    // A dialog or menu is up (or still fading out). Pointer handlers of items
    // underneath would otherwise still see presses through the overlay, so the
    // views are switched off for that time.
    readonly property bool overlayUp: nameDialog.visible || conflictDialog.visible || emptyTrashDialog.visible
                                      || propertiesDialog.visible || contextMenu.visible || searchFilters.visible
                                      || accessDialog.visible

    // Once per run, when the app starts without Full Disk Access (DiskAccess).
    function offerAccessGuide() {
        if (DiskAccess.takeStartupGuide())
            accessDialog.open = true
    }

    // Back from System Settings: see whether access was turned on.
    onActiveChanged: if (active && !DiskAccess.fullDiskAccess) DiskAccess.check()

    Component.onCompleted: {
        nativeHeaderHeight = App.setupMainWindow(window)
        windowButtonsWidth = App.windowButtonsWidth(window)
        offerAccessGuide()
    }

    FileActions {
        id: fileActions
        objectName: "fileActions"
        onRenameRequested: path => nameDialog.openForRename(path)
        onNewFolderRequested: nameDialog.openForNewFolder()
        onPropertiesRequested: paths => propertiesDialog.show(paths)
        onConflictsFound: (names, sources, isMove, directory, fromCut) => {
            conflictDialog.names = names
            conflictDialog.sources = sources
            conflictDialog.isMove = isMove
            conflictDialog.directory = directory
            conflictDialog.fromCut = fromCut
            conflictDialog.open = true
        }
    }

    AppMenuBar {
        id: menuBar
        objectName: "appMenuBar"
        actions: fileActions
        modal: nameDialog.open || conflictDialog.open || emptyTrashDialog.open || propertiesDialog.open
               || contextMenu.open || searchFilters.open || accessDialog.open
        blocked: menuBar.modal || window.activeFocusItem instanceof TextInput
        // As a sheet does on macOS, a dialog keeps the window from closing.
        canCloseWindow: settings.active || !menuBar.modal
        // The key window. Closing the main window quits, as its close button
        // does: the app has one window and no way yet to open another.
        onCloseWindowRequested: settings.active ? settings.close() : window.close()
        onSettingsRequested: { settings.show(); settings.raise(); settings.requestActivate() }
        onSearchRequested: window.searchActive = !window.searchActive
        onLocationRequested: if (!window.overlayUp) header.editLocation()
    }

    Item {
        id: content
        anchors.fill: parent

        Sidebar {
            id: sidebar
            enabled: !window.overlayUp
            z: 1 // its compact header lies over the start of the content header
            width: window.sidebarWidth
            compact: window.sidebarCompact
            headerWidth: window.compactHeaderWidth
            headerRaised: fileList.scrolled
            height: parent.height
            headerHeight: window.headerHeight
            searchActive: window.searchActive
            onSearchToggled: window.searchActive = !window.searchActive
            onDropped: (directory, drop) => fileActions.dropInto(drop, directory)
            onEjectRequested: path => {
                // Leave the volume first: a folder in use keeps it mounted.
                if (Folder.path === path || Folder.path.startsWith(path + "/"))
                    Folder.path = Folder.homePath
                Devices.eject(path)
            }
            onBookmarkChosen: path => {
                if (!Folder.goTo(path))
                    toast.show(qsTr("There is no folder at “%1”").arg(path), "")
            }
            onTrashMenuRequested: scenePosition => {
                const position = content.mapFromItem(null, scenePosition)
                fileMenus.openForTrash(position.x, position.y)
            }
            onBookmarkMenuRequested: (path, scenePosition) => {
                const position = content.mapFromItem(null, scenePosition)
                fileMenus.openForBookmark(path, position.x, position.y)
            }
            onDragStarted: window.startSystemMove()
            onZoomRequested: App.zoom(window)
        }

        ContentHeader {
            id: header
            enabled: !window.overlayUp
            anchors.left: sidebar.right
            anchors.right: parent.right
            height: window.headerHeight
            raised: fileList.scrolled
            leadingInset: window.sidebarCompact ? window.compactHeaderWidth - sidebar.width : 0
            searchActive: window.searchActive
            onSearchClosed: window.searchActive = false
            onLocationClosed: fileList.takeFocus()
            onLocationRejected: location => toast.show(qsTr("There is no folder at “%1”").arg(location), "")
            onViewMenuRequested: (x, y) => fileMenus.openForView(x, y)
            onFiltersRequested: (x, y) => {
                const corner = content.mapFromItem(null, x, y)
                searchFilters.show(corner.x, corner.y)
            }
            onViewFocusRequested: fileList.takeFocus()
            onDragStarted: window.startSystemMove()
            onZoomRequested: App.zoom(window)
        }

        // The sidebar's right edge, below the header: drag it to resize the sidebar.
        Item {
            objectName: "sidebarResizer"
            z: 2
            x: sidebar.width - width
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            width: 6
            enabled: !window.overlayUp

            HoverHandler { cursorShape: Qt.SplitHCursor }
            DragHandler {
                property int startWidth: 0
                target: null
                yAxis.enabled: false
                onActiveChanged: if (active) startWidth = window.sidebarWidth
                onTranslationChanged: if (active) window.resizeSidebar(startWidth + translation.x)
            }
        }

        FileView {
            id: fileList
            objectName: "fileView"
            enabled: !window.overlayUp
            actions: fileActions
            menus: fileMenus
            anchors.left: sidebar.right
            anchors.right: parent.right
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
        }
    }

    PopoverMenu {
        id: contextMenu
        objectName: "contextMenu"
        parent: content
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    SearchFilters {
        id: searchFilters
        objectName: "searchFilters"
        parent: content
        // Once it has faded out: the header is switched off while an overlay is up.
        onVisibleChanged: if (!visible) header.focusSearch()
    }

    // Opening a folder ends the search (core clears it); close the entry too, as upstream.
    Connections {
        target: Folder
        function onPathChanged() { window.searchActive = false }
    }

    FileMenus {
        id: fileMenus
        actions: fileActions
        popover: contextMenu
        onEmptyTrashRequested: emptyTrashDialog.open = true
    }

    SearchingBar {
        parent: fileList
    }

    Toast {
        id: toast
        parent: fileList
        onActionTriggered: FileOps.undo()
    }

    Connections {
        target: FileOps
        function onFinished(message, undoable) { toast.show(message, undoable ? qsTr("Undo") : "") }
        function onFailed(message) { toast.show(message, "") }
    }

    Connections {
        target: Devices
        function onEjected(name) { toast.show(qsTr("“%1” can be removed").arg(name), "") }
        function onEjectFailed(name, message) { toast.show(qsTr("“%1” was not ejected: %2").arg(name).arg(message), "") }
    }

    NameDialog {
        id: nameDialog
        objectName: "nameDialog"
        parent: content
        onAccepted: newPath => fileActions.selectWhenListed([newPath])
        // Hand the keyboard back, or the hidden text field keeps it.
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    ConflictDialog {
        id: conflictDialog
        objectName: "conflictDialog"
        parent: content
        property var sources: []
        property bool isMove: false
        property string directory
        property bool fromCut: false // a dismissed dialog leaves the cut on the clipboard
        onResolved: policy => fileActions.run(sources, isMove, directory, policy, fromCut)
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    PropertiesDialog {
        id: propertiesDialog
        objectName: "propertiesDialog"
        parent: content
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    EmptyTrashDialog {
        id: emptyTrashDialog
        objectName: "emptyTrashDialog"
        parent: content
        onConfirmed: Trash.empty()
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    Connections {
        target: Trash
        function onEmptied() { toast.show(qsTr("Trash emptied"), "") }
        function onEmptyFailed(message) { toast.show(qsTr("The Trash was not emptied: %1").arg(message), "") }
    }

    FullDiskAccessDialog {
        id: accessDialog
        objectName: "fullDiskAccessDialog"
        parent: content
        onGranted: toast.show("Full Disk Access is on", "")
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    SettingsWindow {
        id: settings
        objectName: "settingsWindow"
        transientParent: window
    }
}
