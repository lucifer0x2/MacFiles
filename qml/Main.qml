import QtQuick
import Nautilus
import Nautilus.Native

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

    // A dialog or menu is up (or still fading out). Pointer handlers of items
    // underneath would otherwise still see presses through the overlay, so the
    // views are switched off for that time.
    readonly property bool overlayUp: nameDialog.visible || conflictDialog.visible || contextMenu.visible

    Component.onCompleted: nativeHeaderHeight = App.setupMainWindow(window)

    FileActions {
        id: fileActions
        objectName: "fileActions"
        onRenameRequested: path => nameDialog.openForRename(path)
        onNewFolderRequested: nameDialog.openForNewFolder()
        onConflictsFound: (names, sources, isMove, directory) => {
            conflictDialog.names = names
            conflictDialog.sources = sources
            conflictDialog.isMove = isMove
            conflictDialog.directory = directory
            conflictDialog.open = true
        }
    }

    AppMenuBar {
        actions: fileActions
        blocked: nameDialog.open || conflictDialog.open || contextMenu.open || window.activeFocusItem instanceof TextInput
        onSettingsRequested: { settings.show(); settings.raise(); settings.requestActivate() }
        onSearchRequested: window.searchActive = !window.searchActive
    }

    Item {
        id: content
        anchors.fill: parent

        Sidebar {
            id: sidebar
            enabled: !window.overlayUp
            width: Theme.sidebarWidth
            height: parent.height
            headerHeight: window.headerHeight
            searchActive: window.searchActive
            onSearchToggled: window.searchActive = !window.searchActive
            onDropped: (directory, drop) => fileList.handleDrop(drop, directory)
            onDragStarted: window.startSystemMove()
            onZoomRequested: App.zoom(window)
        }

        ContentHeader {
            id: header
            enabled: !window.overlayUp
            anchors.left: sidebar.right
            anchors.right: parent.right
            height: window.headerHeight
            searchActive: window.searchActive
            onSearchClosed: window.searchActive = false
            onViewMenuRequested: (x, y) => fileMenus.openForView(x, y)
            onDragStarted: window.startSystemMove()
            onZoomRequested: App.zoom(window)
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

    FileMenus {
        id: fileMenus
        actions: fileActions
        popover: contextMenu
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

    NameDialog {
        id: nameDialog
        objectName: "nameDialog"
        parent: content
        onAccepted: newPath => fileActions.pendingSelection = [newPath]
        // Hand the keyboard back, or the hidden text field keeps it.
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    ConflictDialog {
        id: conflictDialog
        parent: content
        property var sources: []
        property bool isMove: false
        property string directory
        onResolved: policy => fileActions.run(sources, isMove, directory, policy)
        onOpenChanged: if (!open) fileList.takeFocus()
    }

    SettingsWindow {
        id: settings
        transientParent: window
    }
}
