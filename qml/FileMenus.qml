import QtQml
import Qt.labs.platform as Platform
import Nautilus
import Nautilus.Native

// Context menus of the file view: one for the selection, one for empty space.
// Icons are Adwaita symbolics shown as template images, so macOS tints them.
QtObject {
    id: root

    required property FileActions actions

    function openForSelection() { itemMenu.open() }
    function openForBackground() { backgroundMenu.open() }

    readonly property bool singleFolder: actions.count === 1 && Folder.isDirAt(actions.selectedRows[0])

    component Entry: Platform.MenuItem {
        property string glyph
        icon.source: glyph ? "qrc:/icons/" + glyph + "-symbolic.svg" : ""
        icon.mask: true
    }

    property Platform.Menu itemMenu: Platform.Menu {
        Entry { text: qsTr("Open"); glyph: "document-open"; onTriggered: root.actions.openSelection() }
        Platform.MenuSeparator {}
        Entry { text: qsTr("Cut"); glyph: "edit-cut"; onTriggered: root.actions.cut() }
        Entry { text: qsTr("Copy"); glyph: "edit-copy"; onTriggered: root.actions.copy() }
        Entry {
            text: qsTr("Paste Into Folder")
            glyph: "edit-paste"
            visible: root.singleFolder
            enabled: Clipboard.canPaste
            onTriggered: root.actions.pasteInto(root.actions.selectedPaths[0])
        }
        Platform.MenuSeparator {}
        Entry {
            text: qsTr("Rename…")
            glyph: "document-edit"
            enabled: root.actions.count === 1
            onTriggered: root.actions.rename()
        }
        Entry { text: qsTr("Move to Trash"); glyph: "user-trash"; onTriggered: root.actions.trash() }
        Platform.MenuSeparator {}
        Entry { text: qsTr("Copy Location"); glyph: "go-jump"; onTriggered: root.actions.copyLocation() }
        Entry { text: qsTr("Show in Finder"); glyph: "system-file-manager"; onTriggered: root.actions.showInFinder() }
    }

    property Platform.Menu backgroundMenu: Platform.Menu {
        Entry { text: qsTr("New Folder…"); glyph: "folder-new"; onTriggered: root.actions.newFolder() }
        Platform.MenuSeparator {}
        Entry {
            text: qsTr("Paste")
            glyph: "edit-paste"
            enabled: Clipboard.canPaste
            onTriggered: root.actions.paste()
        }
        Entry { text: qsTr("Select All"); glyph: "edit-select-all"; onTriggered: root.actions.selectAll() }
        Platform.MenuSeparator {}
        Entry { text: qsTr("Copy Location"); glyph: "go-jump"; onTriggered: root.actions.copyLocation() }
        Entry { text: qsTr("Show in Finder"); glyph: "system-file-manager"; onTriggered: root.actions.showInFinder() }
    }
}
