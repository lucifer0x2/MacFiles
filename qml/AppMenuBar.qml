import QtQml
import QtQuick
import Qt.labs.platform as Platform
import Nautilus.Native

// The system menu bar. It replaces the hamburger menu of the GNOME header bar.
Platform.MenuBar {
    id: root

    signal settingsRequested()
    signal searchRequested()

    Platform.Menu {
        title: qsTr("File")
        Platform.MenuItem {
            text: qsTr("Settings…")
            role: Platform.MenuItem.PreferencesRole
            shortcut: StandardKey.Preferences
            onTriggered: root.settingsRequested()
        }
    }

    Platform.Menu {
        title: qsTr("Edit")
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
