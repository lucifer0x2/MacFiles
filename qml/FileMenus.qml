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
            entry(qsTr("Cut"), "edit-cut", () => actions.cut()),
            entry(qsTr("Copy"), "edit-copy", () => actions.copy()),
        ]
        if (single && Folder.isDirAt(actions.selectedRows[0])) {
            const folder = actions.selectedPaths[0]
            items.push(entry(qsTr("Paste Into Folder"), "edit-paste", () => actions.pasteInto(folder), Clipboard.canPaste))
        }
        items.push(separator,
                   entry(qsTr("Rename…"), "document-edit", () => actions.rename(), single),
                   entry(qsTr("Move to Trash"), "user-trash", () => actions.trash()),
                   separator,
                   entry(qsTr("Copy Location"), "go-jump", () => actions.copyLocation()),
                   entry(qsTr("Show in Finder"), "system-file-manager", () => actions.showInFinder()))
        popover.show(items, x, y)
    }

    function openForBackground(x, y) {
        const actions = root.actions
        popover.show([
            entry(qsTr("New Folder…"), "folder-new", () => actions.newFolder()),
            separator,
            entry(qsTr("Paste"), "edit-paste", () => actions.paste(), Clipboard.canPaste),
            entry(qsTr("Select All"), "edit-select-all", () => actions.selectAll()),
            separator,
            entry(qsTr("Copy Location"), "go-jump", () => actions.copyLocation()),
            entry(qsTr("Show in Finder"), "system-file-manager", () => actions.showInFinder()),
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
