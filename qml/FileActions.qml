import QtQml
import QtQml.Models
import Nautilus.Native

// What the user can do with the selection in the current folder. The menu
// bar, the context menus and keyboard handling all go through this object.
QtObject {
    id: root

    required property ItemSelectionModel selection

    readonly property var selectedRows: selection.selectedIndexes.map(index => index.row).sort((a, b) => a - b)
    readonly property var selectedPaths: selectedRows.map(row => Folder.pathAt(row))
    readonly property int count: selectedRows.length

    signal renameRequested(string path)
    signal newFolderRequested()
    signal conflictsFound(var names, var sources, bool isMove)

    // Paths to select once the folder listing catches up with a change.
    property var pendingSelection: []
    property var savedSelection: []

    function selectOnly(row) {
        selection.select(Folder.index(row, 0), ItemSelectionModel.ClearAndSelect)
    }

    function toggle(row) {
        selection.select(Folder.index(row, 0), ItemSelectionModel.Toggle)
    }

    function selectRange(from, to) {
        selection.clearSelection()
        for (let row = Math.min(from, to); row <= Math.max(from, to); ++row)
            selection.select(Folder.index(row, 0), ItemSelectionModel.Select)
    }

    function selectAll() {
        selectRange(0, Folder.rowCount() - 1)
    }

    function isSelected(row) {
        return selectedRows.includes(row)
    }

    function openSelection() {
        if (count === 1 && Folder.isDirAt(selectedRows[0])) {
            Folder.open(selectedRows[0])
            return
        }
        for (const row of selectedRows) {
            if (!Folder.isDirAt(row))
                App.openExternally(Folder.pathAt(row))
        }
    }

    function copy() {
        if (count > 0)
            Clipboard.copy(selectedPaths)
    }

    function cut() {
        if (count > 0)
            Clipboard.cut(selectedPaths)
    }

    function paste() {
        const sources = Clipboard.paths()
        if (sources.length === 0)
            return
        const isMove = Clipboard.isCut()
        const names = FileOps.conflicts(sources, Folder.path)
        if (names.length > 0)
            conflictsFound(names, sources, isMove)
        else
            transfer(sources, isMove, 0)
    }

    function transfer(sources, isMove, policy) {
        if (isMove) {
            FileOps.move(sources, Folder.path, policy)
            Clipboard.clear()
        } else {
            FileOps.copy(sources, Folder.path, policy)
        }
    }

    function trash() {
        if (count > 0)
            FileOps.trash(selectedPaths)
    }

    function rename() {
        if (count === 1)
            renameRequested(selectedPaths[0])
    }

    function newFolder() {
        newFolderRequested()
    }

    // The listing is rebuilt whenever the folder changes on disk; carry the
    // selection across by path.
    property Connections folderWatch: Connections {
        target: Folder
        function onModelAboutToBeReset() { root.savedSelection = root.selectedPaths }
        function onModelReset() {
            const wanted = root.pendingSelection.length > 0 ? root.pendingSelection : root.savedSelection
            for (const path of wanted) {
                const row = Folder.rowOf(path)
                if (row >= 0)
                    root.selection.select(Folder.index(row, 0), ItemSelectionModel.Select)
            }
            if (root.pendingSelection.some(path => Folder.rowOf(path) >= 0))
                root.pendingSelection = []
        }
        function onPathChanged() {
            root.pendingSelection = []
            root.selection.clearSelection()
        }
    }
}
