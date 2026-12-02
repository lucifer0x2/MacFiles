import QtQml
import MacFiles

// What the user can do with the selection in the current folder. The menu
// bar, the context menus, drag and drop and keyboard handling all go through
// this object. It also owns the selection with its Shift anchor and keyboard
// cursor, all kept by path: rows move when search hits are inserted or the
// folder is listed again, paths do not.
QtObject {
    id: root

    // In the order the items were selected. `selectedSet` holds the same paths
    // for constant-time lookups from the items of the view.
    property var selectedPaths: []
    property var selectedSet: new Set()
    readonly property int count: selectedPaths.length
    property string anchorPath // where a Shift range starts
    property string cursorPath // the item keyboard navigation moves from

    signal renameRequested(string path)
    signal newFolderRequested()
    signal propertiesRequested(var paths)
    // `fromCut`: the sources are a cut on the clipboard, which ends once they move.
    signal conflictsFound(var names, var sources, bool isMove, string directory, bool fromCut)

    // Paths to select once the folder listing catches up with a change; given
    // up after the next listing, found or not.
    property var pendingSelection: []

    // --- selection -----------------------------------------------------------

    function setPaths(paths) {
        const set = new Set(paths)
        selectedSet = set
        selectedPaths = Array.from(set)
    }

    // Selects `rows`, on top of `keep` (paths that stay selected).
    function selectRows(rows, keep) {
        const sorted = Array.from(new Set(rows)).sort((a, b) => a - b)
        setPaths((keep || []).concat(sorted.map(row => Folder.pathAt(row)).filter(path => path !== "")))
    }

    function setSelection(rows) {
        selectRows(rows)
    }

    function clearSelection() {
        anchorPath = ""
        cursorPath = ""
        if (count > 0)
            setPaths([])
    }

    function selectOnly(row) {
        selectRows([row])
    }

    function toggle(row) {
        const path = Folder.pathAt(row)
        setPaths(selectedSet.has(path) ? selectedPaths.filter(other => other !== path) : selectedPaths.concat(path))
    }

    // Selects from..to inclusive, on top of `keep` (paths that stay selected).
    function selectRange(from, to, keep) {
        const rows = []
        for (let row = Math.max(0, Math.min(from, to)); row <= Math.min(Folder.rowCount() - 1, Math.max(from, to)); ++row)
            rows.push(row)
        selectRows(rows, keep)
    }

    function selectAll() {
        selectRange(0, Folder.rowCount() - 1)
    }

    function isSelected(row) {
        return selectedSet.has(Folder.pathAt(row))
    }

    // A click on the item at `row`: Shift extends from the anchor, Cmd toggles.
    function click(row, modifiers) {
        const path = Folder.pathAt(row)
        const anchor = Folder.rowOf(anchorPath)
        if ((modifiers & Qt.ShiftModifier) && anchor >= 0) {
            selectRange(anchor, row)
        } else {
            if (modifiers & Qt.ControlModifier) // Cmd on macOS
                toggle(row)
            else
                selectOnly(row)
            anchorPath = path
        }
        cursorPath = path
    }

    // A right-click or a drag on `row`: an item outside the selection becomes it.
    function grab(row) {
        const path = Folder.pathAt(row)
        if (!selectedSet.has(path)) {
            selectOnly(row)
            anchorPath = path
        }
        cursorPath = path
    }

    // Moves the keyboard cursor `delta` rows, extending the selection from the
    // anchor when `extend`; returns the new row, or -1 in an empty folder.
    function moveCursor(delta, extend) {
        const total = Folder.rowCount()
        if (total === 0)
            return -1
        const cursor = Folder.rowOf(cursorPath)
        const next = Math.max(0, Math.min(total - 1, cursor < 0 ? 0 : cursor + delta))
        const anchor = Folder.rowOf(anchorPath)
        const path = Folder.pathAt(next)
        if (extend && anchor >= 0) {
            selectRange(anchor, next)
        } else {
            selectOnly(next)
            anchorPath = path
        }
        cursorPath = path
        return next
    }

    // Selects `paths` now if the listing has them, else after the next listing.
    function selectWhenListed(paths) {
        const found = paths.filter(path => Folder.rowOf(path) >= 0)
        pendingSelection = found.length > 0 ? [] : paths
        if (found.length > 0)
            setPaths(found)
    }

    // Sorted rows of those `paths` that are listed. A few paths are looked up
    // one by one; many are matched in one pass over the listing.
    function rowsOf(paths) {
        const rows = []
        if (paths.length <= 16) {
            for (const path of paths) {
                const row = Folder.rowOf(path)
                if (row >= 0)
                    rows.push(row)
            }
            return rows.sort((a, b) => a - b)
        }
        const wanted = new Set(paths)
        for (let row = 0, total = Folder.rowCount(); row < total; ++row) {
            if (wanted.has(Folder.pathAt(row)))
                rows.push(row)
        }
        return rows
    }

    function selectedRows() {
        return rowsOf(selectedPaths)
    }

    // The one selected item when it is a folder, else "".
    function singleFolder() {
        return count === 1 && Folder.isDirAt(Folder.rowOf(selectedPaths[0])) ? selectedPaths[0] : ""
    }

    // The one selected item when it is a package (an application or alike), else "".
    function singlePackage() {
        return count === 1 && Folder.isPackageAt(Folder.rowOf(selectedPaths[0])) ? selectedPaths[0] : ""
    }

    // --- actions -------------------------------------------------------------

    // Enters the selected package as a folder, as Finder's command of that name.
    function showPackageContents() {
        const path = singlePackage()
        if (path)
            Folder.path = path
    }

    function openSelection() {
        const rows = selectedRows()
        if (rows.length === 1 && Folder.isDirAt(rows[0])) {
            Folder.open(rows[0])
            return
        }
        for (const row of rows) {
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
        if (sources.length > 0)
            transferTo(sources, Clipboard.isCut(), directory, Clipboard.isCut())
    }

    // Copies or moves `sources` into `directory`, asking first when names collide.
    function transferTo(sources, isMove, directory, fromCut) {
        if (sources.length === 0)
            return
        const names = FileOps.conflicts(sources, directory)
        if (names.length > 0)
            conflictsFound(names, sources, isMove, directory, !!fromCut)
        else
            run(sources, isMove, directory, 0, fromCut)
    }

    // A pasted cut ends here, when the move runs; a dismissed conflict keeps it.
    function run(sources, isMove, directory, policy, fromCut) {
        if (isMove && fromCut && Clipboard.isCut())
            Clipboard.clear()
        if (isMove)
            FileOps.move(sources, directory, policy)
        else
            FileOps.copy(sources, directory, policy)
    }

    // Items dragged inside the app move, or copy with Option held. Items
    // coming from another app are always copied, never moved out from under it.
    function dropInto(drop, directory) {
        const paths = App.localPaths(drop.urls)
        const internal = App.isOwnDrag(paths)
        const copy = !internal || App.optionKeyHeld()
        if (paths.length === 0 || paths.includes(directory) || (internal && !copy && directory === Folder.path)) {
            drop.accepted = false
            return
        }
        drop.accept(copy ? Qt.CopyAction : Qt.MoveAction)
        transferTo(paths, !copy, directory)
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

    // The listing is rebuilt whenever the folder changes on disk; the selection
    // keeps the paths that are still listed. Rows inserted by a search leave it
    // as it is. Opening another folder clears it.
    function followListing() {
        const pending = pendingSelection
        pendingSelection = []
        const found = pending.length > 0 ? rowsOf(pending) : []
        const rows = found.length > 0 ? found : selectedRows()
        if (found.length > 0 || rows.length !== count)
            selectRows(rows)
    }

    property Connections folderWatch: Connections {
        target: Folder
        function onModelReset() { root.followListing() }
        function onRowsAboutToBeRemoved(parent, first, last) {
            if (root.count === 0)
                return
            const removed = new Set()
            for (let row = first; row <= last; ++row)
                removed.add(Folder.pathAt(row))
            if (root.selectedPaths.some(path => removed.has(path)))
                root.setPaths(root.selectedPaths.filter(path => !removed.has(path)))
        }
        function onPathChanged() {
            root.pendingSelection = []
            root.clearSelection()
        }
    }
}
