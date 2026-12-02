import QtQml
import Nautilus.Native

// What the user can do with the selection in the current folder. The menu
// bar, the context menus, drag and drop and keyboard handling all go through
// this object. It also owns the selection: a sorted list of row numbers.
QtObject {
    id: root

    property var selectedRows: []
    readonly property var selectedPaths: selectedRows.map(row => Folder.pathAt(row))
    readonly property int count: selectedRows.length

    signal renameRequested(string path)
    signal newFolderRequested()
    signal propertiesRequested(var paths)
    signal conflictsFound(var names, var sources, bool isMove, string directory)

    // Paths to select once the folder listing catches up with a change.
    property var pendingSelection: []
    property var savedSelection: []

    // --- selection -----------------------------------------------------------

    function setSelection(rows) {
        selectedRows = Array.from(new Set(rows)).sort((a, b) => a - b)
    }

    function clearSelection() {
        if (selectedRows.length > 0)
            selectedRows = []
    }

    function selectOnly(row) {
        setSelection([row])
    }

    function toggle(row) {
        setSelection(isSelected(row) ? selectedRows.filter(other => other !== row) : selectedRows.concat(row))
    }

    // Selects from..to inclusive, on top of `keep` (rows that stay selected).
    function selectRange(from, to, keep) {
        const rows = keep ? keep.slice() : []
        for (let row = Math.max(0, Math.min(from, to)); row <= Math.min(Folder.rowCount() - 1, Math.max(from, to)); ++row)
            rows.push(row)
        setSelection(rows)
    }

    function selectAll() {
        selectRange(0, Folder.rowCount() - 1)
    }

    function isSelected(row) {
        return selectedRows.includes(row)
    }

    // --- actions -------------------------------------------------------------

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
        pasteInto(Folder.path)
    }

    function pasteInto(directory) {
        const sources = Clipboard.paths()
        if (sources.length === 0)
            return
        const isMove = Clipboard.isCut()
        if (isMove)
            Clipboard.clear()
        transferTo(sources, isMove, directory)
    }

    // Copies or moves `sources` into `directory`, asking first when names collide.
    function transferTo(sources, isMove, directory) {
        if (sources.length === 0)
            return
        const names = FileOps.conflicts(sources, directory)
        if (names.length > 0)
            conflictsFound(names, sources, isMove, directory)
        else
            run(sources, isMove, directory, 0)
    }

    function run(sources, isMove, directory, policy) {
        if (isMove)
            FileOps.move(sources, directory, policy)
        else
            FileOps.copy(sources, directory, policy)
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

    // The selection, or the current folder when nothing is selected.
    function copyLocation() {
        App.copyText(count > 0 ? selectedPaths.join("\n") : Folder.path)
    }

    function showProperties() {
        propertiesRequested(count > 0 ? selectedPaths : [Folder.path])
    }

    function showInFinder() {
        App.revealInFinder(count > 0 ? selectedPaths : [Folder.path])
    }

    // The listing is rebuilt whenever the folder changes on disk; carry the
    // selection across by path. After navigating, none of the old paths exist
    // in the new listing, so the selection ends up empty.
    property Connections folderWatch: Connections {
        target: Folder
        function onModelAboutToBeReset() { root.savedSelection = root.selectedPaths }
        function onModelReset() {
            const wanted = root.pendingSelection.length > 0 ? root.pendingSelection : root.savedSelection
            const rows = wanted.map(path => Folder.rowOf(path)).filter(row => row >= 0)
            if (root.pendingSelection.length > 0 && rows.length > 0)
                root.pendingSelection = []
            root.setSelection(rows)
        }
        function onPathChanged() {
            root.pendingSelection = []
            root.clearSelection()
        }
    }
}
