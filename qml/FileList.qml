import QtQuick
import Qt.labs.platform as Platform
import Nautilus
import Nautilus.Native

// List view of the current folder: selection by mouse and keyboard, and the
// context menus.
Rectangle {
    id: root

    required property FileActions actions
    property int anchorRow: -1 // where a Shift range starts
    property int cursorRow: -1 // the row keyboard navigation moves from

    color: Theme.viewBg

    function takeFocus() {
        list.forceActiveFocus()
    }

    function moveCursor(delta, extend) {
        if (list.count === 0)
            return
        const next = Math.max(0, Math.min(list.count - 1, cursorRow < 0 ? 0 : cursorRow + delta))
        cursorRow = next
        if (extend && anchorRow >= 0) {
            actions.selectRange(anchorRow, next)
        } else {
            anchorRow = next
            actions.selectOnly(next)
        }
        list.positionViewAtIndex(next, ListView.Contain)
    }

    function handlePress(row, button, modifiers) {
        list.forceActiveFocus()
        if (button === Qt.RightButton) {
            if (!actions.isSelected(row)) {
                actions.selectOnly(row)
                anchorRow = row
            }
            cursorRow = row
            itemMenu.open()
            return
        }
        if ((modifiers & Qt.ShiftModifier) && anchorRow >= 0) {
            actions.selectRange(anchorRow, row)
        } else if (modifiers & Qt.ControlModifier) { // Cmd on macOS
            actions.toggle(row)
            anchorRow = row
        } else {
            actions.selectOnly(row)
            anchorRow = row
        }
        cursorRow = row
    }

    // Clicks on empty space.
    TapHandler {
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onTapped: (point, button) => {
            list.forceActiveFocus()
            root.actions.selection.clearSelection()
            root.anchorRow = -1
            root.cursorRow = -1
            if (button === Qt.RightButton)
                backgroundMenu.open()
        }
    }

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: 6
        clip: true
        spacing: 2
        model: Folder
        focus: true
        activeFocusOnTab: true

        Accessible.role: Accessible.List
        Accessible.name: qsTr("Files")

        delegate: FileRow {
            width: ListView.view.width
            selected: root.actions.selectedRows.includes(index)
            onPressed: (row, button, modifiers) => root.handlePress(row, button, modifiers)
            onActivated: row => {
                root.actions.selectOnly(row)
                root.actions.openSelection()
            }
        }

        Keys.onUpPressed: event => root.moveCursor(-1, event.modifiers & Qt.ShiftModifier)
        Keys.onDownPressed: event => root.moveCursor(1, event.modifiers & Qt.ShiftModifier)
        Keys.onReturnPressed: root.actions.rename() // Return renames, as in Finder
        Keys.onEscapePressed: root.actions.selection.clearSelection()
    }

    Text {
        anchors.centerIn: parent
        visible: list.count === 0
        text: Folder.filter ? qsTr("No results") : qsTr("Folder is empty")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize + 4
    }

    Platform.Menu {
        id: itemMenu
        Platform.MenuItem { text: qsTr("Open"); onTriggered: root.actions.openSelection() }
        Platform.MenuSeparator {}
        Platform.MenuItem { text: qsTr("Cut"); onTriggered: root.actions.cut() }
        Platform.MenuItem { text: qsTr("Copy"); onTriggered: root.actions.copy() }
        Platform.MenuItem {
            text: qsTr("Paste")
            enabled: Clipboard.canPaste
            onTriggered: root.actions.paste()
        }
        Platform.MenuSeparator {}
        Platform.MenuItem {
            text: qsTr("Rename…")
            enabled: root.actions.count === 1
            onTriggered: root.actions.rename()
        }
        Platform.MenuItem { text: qsTr("Move to Trash"); onTriggered: root.actions.trash() }
    }

    Platform.Menu {
        id: backgroundMenu
        Platform.MenuItem { text: qsTr("New Folder…"); onTriggered: root.actions.newFolder() }
        Platform.MenuSeparator {}
        Platform.MenuItem {
            text: qsTr("Paste")
            enabled: Clipboard.canPaste
            onTriggered: root.actions.paste()
        }
        Platform.MenuItem { text: qsTr("Select All"); onTriggered: root.actions.selectAll() }
    }

    Connections {
        target: Folder
        function onPathChanged() {
            root.anchorRow = -1
            root.cursorRow = -1
        }
    }
}
