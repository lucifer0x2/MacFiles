import QtQml
import QtQuick
import Qt.labs.platform as Platform
import Nautilus
import Nautilus.Native

// The system menu bar. It replaces the hamburger menu of the GNOME header bar.
Platform.MenuBar {
    id: root

    required property FileActions actions
    // True while a text field or a dialog has the keyboard: file shortcuts
    // such as Cmd+C must then reach the text field instead.
    property bool blocked: false

    signal settingsRequested()
    signal searchRequested()

    Platform.Menu {
        title: qsTr("File")
        Platform.MenuItem {
            text: qsTr("New Folder…")
            shortcut: "Ctrl+Shift+N"
            enabled: !root.blocked
            onTriggered: root.actions.newFolder()
        }
        Platform.MenuItem {
            text: qsTr("Open")
            shortcut: "Ctrl+O"
            enabled: !root.blocked && root.actions.count > 0
            onTriggered: root.actions.openSelection()
        }
        Platform.MenuSeparator {}
        Platform.MenuItem {
            text: qsTr("Rename…")
            enabled: !root.blocked && root.actions.count === 1
            onTriggered: root.actions.rename()
        }
        Platform.MenuItem {
            text: qsTr("Move to Trash")
            shortcut: "Ctrl+Backspace"
            enabled: !root.blocked && root.actions.count > 0
            onTriggered: root.actions.trash()
        }
        Platform.MenuItem {
            text: qsTr("Settings…")
            role: Platform.MenuItem.PreferencesRole
            shortcut: StandardKey.Preferences
            onTriggered: root.settingsRequested()
        }
    }

    // Cut, Copy, Paste and Select All carry NoRole on purpose: with the default
    // role macOS routes them to the focused view as text-editing commands and
    // onTriggered never runs.
    Platform.Menu {
        title: qsTr("Edit")
        Platform.MenuItem {
            text: FileOps.undoLabel ? qsTr("Undo %1").arg(FileOps.undoLabel) : qsTr("Undo")
            shortcut: StandardKey.Undo
            enabled: !root.blocked && FileOps.canUndo
            onTriggered: FileOps.undo()
        }
        Platform.MenuItem {
            text: FileOps.redoLabel ? qsTr("Redo %1").arg(FileOps.redoLabel) : qsTr("Redo")
            shortcut: StandardKey.Redo
            enabled: !root.blocked && FileOps.canRedo
            onTriggered: FileOps.redo()
        }
        Platform.MenuSeparator {}
        Platform.MenuItem {
            text: qsTr("Cut")
            shortcut: StandardKey.Cut
            role: Platform.MenuItem.NoRole
            enabled: !root.blocked && root.actions.count > 0
            onTriggered: root.actions.cut()
        }
        Platform.MenuItem {
            text: qsTr("Copy")
            shortcut: StandardKey.Copy
            role: Platform.MenuItem.NoRole
            enabled: !root.blocked && root.actions.count > 0
            onTriggered: root.actions.copy()
        }
        Platform.MenuItem {
            text: qsTr("Paste")
            shortcut: StandardKey.Paste
            role: Platform.MenuItem.NoRole
            enabled: !root.blocked && Clipboard.canPaste
            onTriggered: root.actions.paste()
        }
        Platform.MenuItem {
            text: qsTr("Select All")
            shortcut: StandardKey.SelectAll
            role: Platform.MenuItem.NoRole
            enabled: !root.blocked
            onTriggered: root.actions.selectAll()
        }
        Platform.MenuSeparator {}
        Platform.MenuItem {
            text: qsTr("Search")
            shortcut: StandardKey.Find
            onTriggered: root.searchRequested()
        }
    }

    Platform.Menu {
        title: qsTr("View")

        Platform.Menu {
            id: themeMenu
            title: qsTr("Theme")

            Platform.MenuItem {
                text: qsTr("Automatic")
                checkable: true
                checked: ThemeManager.selection === ""
                onTriggered: ThemeManager.selection = ""
            }
            Platform.MenuSeparator {}
        }

        Platform.MenuItem {
            text: qsTr("Reload Themes")
            shortcut: "Ctrl+Shift+R"
            onTriggered: ThemeManager.reload()
        }
    }

    Platform.Menu {
        title: qsTr("Go")
        Platform.MenuItem {
            text: qsTr("Back")
            shortcut: "Ctrl+["
            enabled: Folder.canGoBack
            onTriggered: Folder.goBack()
        }
        Platform.MenuItem {
            text: qsTr("Forward")
            shortcut: "Ctrl+]"
            enabled: Folder.canGoForward
            onTriggered: Folder.goForward()
        }
        Platform.MenuItem {
            text: qsTr("Enclosing Folder")
            shortcut: "Ctrl+Up"
            enabled: Folder.canGoUp
            onTriggered: Folder.goUp()
        }
    }

    // One entry per theme, after "Automatic" and the separator.
    property Instantiator themeItems: Instantiator {
        model: ThemeManager.themes
        delegate: Platform.MenuItem {
            required property var modelData
            text: modelData.name
            checkable: true
            checked: ThemeManager.selection === modelData.name
            onTriggered: ThemeManager.selection = modelData.name
        }
        onObjectAdded: (index, object) => themeMenu.insertItem(index + 2, object)
        onObjectRemoved: (index, object) => themeMenu.removeItem(object)
    }
}
