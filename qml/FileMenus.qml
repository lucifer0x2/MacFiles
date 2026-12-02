import QtQml
import Nautilus
import Nautilus.Native

// Context menus of the file view: one for the selection, one for empty space.
// They are shown by a PopoverMenu; (x, y) is where the pointer was, in the
// popover's coordinates.
QtObject {
    id: root

    required property FileActions actions
    required property PopoverMenu popover
    signal emptyTrashRequested() // to be confirmed first

    readonly property var separator: ({ separator: true })

    function entry(text, icon, run, enabled) {
        return { text: text, icon: icon ? icon + "-symbolic" : "", run: run, enabled: enabled !== false, separator: false }
    }

    function openForSelection(x, y) {
        const actions = root.actions
        const single = actions.count === 1
        const items = [
            entry(qsTr("Open"), "document-open", () => actions.openSelection()),
            separator,
        ]
        if (Trash.holds(Folder.path)) {
            const paths = actions.selectedPaths
            items.push(entry(qsTr("Restore from Trash"), "go-jump", () => Trash.restore(paths), Trash.canRestore(paths)),
                       separator)
        }
        items.push(
            entry(qsTr("Cut"), "edit-cut", () => actions.cut()),
            entry(qsTr("Copy"), "edit-copy", () => actions.copy()))
        if (single && Folder.isDirAt(actions.selectedRows[0])) {
            const folder = actions.selectedPaths[0]
            items.push(entry(qsTr("Paste Into Folder"), "edit-paste", () => actions.pasteInto(folder), Clipboard.canPaste))
        }
        const bookmarkable = single && Folder.isDirAt(actions.selectedRows[0]) && !Bookmarks.contains(actions.selectedPaths[0])
        items.push(separator,
                   entry(qsTr("Rename…"), "document-edit", () => actions.rename(), single),
                   entry(qsTr("Move to Trash"), "user-trash", () => actions.trash()),
                   separator)
        if (bookmarkable) {
            const folder = actions.selectedPaths[0]
            items.push(entry(qsTr("Add to Bookmarks"), "folder", () => Bookmarks.add(folder)))
        }
        items.push(entry(qsTr("Copy Location"), "go-jump", () => actions.copyLocation()),
                   entry(qsTr("Show in Finder"), "system-file-manager", () => actions.showInFinder()),
                   separator,
                   entry(qsTr("Properties"), "document-properties", () => actions.showProperties()))
        popover.show(items, x, y)
    }

    function openForBackground(x, y) {
        const actions = root.actions
        const items = []
        if (Trash.holds(Folder.path))
            items.push(entry(qsTr("Empty Trash…"), "user-trash", () => root.emptyTrashRequested()), separator)
        else
            items.push(entry(qsTr("New Folder…"), "folder-new", () => actions.newFolder()), separator)
        items.push(entry(qsTr("Paste"), "edit-paste", () => actions.paste(), Clipboard.canPaste),
                   entry(qsTr("Select All"), "edit-select-all", () => actions.selectAll()),
                   separator)
        if (!Trash.holds(Folder.path)) {
            const here = Folder.path
            items.push(Bookmarks.contains(here)
                       ? entry(qsTr("Remove from Bookmarks"), "folder", () => Bookmarks.remove(here))
                       : entry(qsTr("Add to Bookmarks"), "folder", () => Bookmarks.add(here)))
        }
        items.push(entry(qsTr("Copy Location"), "go-jump", () => actions.copyLocation()),
                   entry(qsTr("Show in Finder"), "system-file-manager", () => actions.showInFinder()),
                   separator,
                   entry(qsTr("Properties"), "document-properties", () => actions.showProperties()))
        popover.show(items, x, y)
    }

    // For the Trash in the sidebar.
    function openForTrash(x, y) {
        popover.show([
            entry(qsTr("Open"), "document-open", () => Folder.path = Trash.path),
            separator,
            entry(qsTr("Empty Trash…"), "user-trash", () => root.emptyTrashRequested()),
        ], x, y)
    }

    // For a bookmark in the sidebar.
    function openForBookmark(path, x, y) {
        popover.show([
            entry(qsTr("Open"), "document-open", () => Folder.path = path),
            separator,
            entry(qsTr("Remove from Bookmarks"), "user-trash", () => Bookmarks.remove(path)),
        ], x, y)
    }

    // Sort order and hidden files, opened from the header bar. The entry in
    // effect carries a check mark. Orders and their names are upstream's.
    function openForView(x, y) {
        const sorted = (key, descending) => ViewSettings.sortKey === key && ViewSettings.sortDescending === descending
        const sort = (text, key, descending) => entry(text, sorted(key, descending) ? "object-select" : "",
                                                      () => ViewSettings.setSort(key, descending))
        popover.show([
            sort(qsTr("A-Z"), 0, false),
            sort(qsTr("Z-A"), 0, true),
            sort(qsTr("Last Modified"), 2, true),
            sort(qsTr("First Modified"), 2, false),
            sort(qsTr("Size"), 1, true),
            sort(qsTr("Type"), 3, false),
            separator,
            entry(qsTr("Show Hidden Files"), ViewSettings.showHidden ? "object-select" : "",
                  () => ViewSettings.showHidden = !ViewSettings.showHidden),
        ], x - 230, y)
    }
}
