import QtQuick
import Nautilus
import Nautilus.Native

// The current folder as a list or a grid (ViewSettings.grid). Both share what
// is here: selection by mouse, rubber band and keyboard, drag and drop, and
// the context menus. Items are addressed by model row in either view.
Rectangle {
    id: root

    required property FileActions actions
    required property FileMenus menus
    property int anchorRow: -1 // where a Shift range starts
    property int cursorRow: -1 // the item keyboard navigation moves from

    // Geometry of the view in use: items lie on a grid of `columns` columns
    // with one item every (pitchX, pitchY) in content coordinates.
    readonly property bool grid: ViewSettings.grid
    readonly property Flickable flick: grid ? gridView : list
    readonly property bool scrolled: flick.contentY > 0 // not at its top
    readonly property int columns: grid ? gridView.columns : 1
    readonly property real pitchX: grid ? gridView.cellWidth : list.width
    readonly property real pitchY: grid ? gridView.cellHeight : list.rowHeight + list.spacing
    readonly property int sizeColumn: 80
    readonly property int modifiedColumn: 130

    color: Theme.viewBg

    onGridChanged: Qt.callLater(takeFocus)

    function takeFocus() {
        flick.forceActiveFocus()
    }

    function moveCursor(delta, extend) {
        if (flick.count === 0)
            return
        const next = Math.max(0, Math.min(flick.count - 1, cursorRow < 0 ? 0 : cursorRow + delta))
        cursorRow = next
        if (extend && anchorRow >= 0) {
            actions.selectRange(anchorRow, next)
        } else {
            anchorRow = next
            actions.selectOnly(next)
        }
        flick.positionViewAtIndex(next, grid ? GridView.Contain : ListView.Contain)
    }

    function handlePress(row, button, modifiers, scenePosition) {
        takeFocus()
        if (button === Qt.RightButton) {
            if (!actions.isSelected(row)) {
                actions.selectOnly(row)
                anchorRow = row
            }
            cursorRow = row
            menus.openForSelection(scenePosition.x, scenePosition.y)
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

    function activate(row) {
        actions.selectOnly(row)
        actions.openSelection()
    }

    // Dragging an item drags the whole selection; an unselected item becomes it.
    function startDrag(row, item) {
        if (!actions.isSelected(row)) {
            actions.selectOnly(row)
            anchorRow = row
        }
        App.startFileDrag(item, actions.selectedPaths)
    }

    // Items dragged inside the app move, or copy with Option held. Items
    // coming from another app are always copied, never moved out from under it.
    function handleDrop(drop, directory) {
        const paths = App.localPaths(drop.urls)
        const internal = App.isOwnDrag(paths)
        const copy = !internal || App.optionKeyHeld()
        if (paths.length === 0 || paths.includes(directory) || (internal && !copy && directory === Folder.path)) {
            drop.accepted = false
            return
        }
        drop.accept(copy ? Qt.CopyAction : Qt.MoveAction)
        actions.transferTo(paths, !copy, directory)
    }

    function scrollBy(pixels) {
        const limit = Math.max(0, flick.contentHeight - flick.height)
        flick.contentY = Math.max(0, Math.min(limit, flick.contentY + pixels))
    }

    // A point of `area` in the content coordinates of the view in use.
    function contentPoint(point) {
        const local = area.mapToItem(flick, point.x, point.y)
        return Qt.point(local.x + flick.contentX, local.y + flick.contentY)
    }

    // Rows of the items a rectangle touches; `a` and `b` are opposite corners
    // in content coordinates.
    function rowsBetween(a, b) {
        const rows = []
        if (Math.max(a.x, b.x) < 0 || Math.max(a.y, b.y) < 0)
            return rows
        const firstColumn = Math.max(0, Math.floor(Math.min(a.x, b.x) / pitchX))
        const lastColumn = Math.min(columns - 1, Math.floor(Math.max(a.x, b.x) / pitchX))
        const firstLine = Math.max(0, Math.floor(Math.min(a.y, b.y) / pitchY))
        const lastLine = Math.min(Math.ceil(flick.count / columns) - 1, Math.floor(Math.max(a.y, b.y) / pitchY))
        for (let line = firstLine; line <= lastLine; ++line) {
            for (let column = firstColumn; column <= lastColumn; ++column) {
                if (line * columns + column < flick.count)
                    rows.push(line * columns + column)
            }
        }
        return rows
    }

    Keys.onUpPressed: event => moveCursor(-columns, event.modifiers & Qt.ShiftModifier)
    Keys.onDownPressed: event => moveCursor(columns, event.modifiers & Qt.ShiftModifier)
    Keys.onLeftPressed: event => { if (grid) moveCursor(-1, event.modifiers & Qt.ShiftModifier) }
    Keys.onRightPressed: event => { if (grid) moveCursor(1, event.modifiers & Qt.ShiftModifier) }
    Keys.onReturnPressed: actions.rename() // Return renames, as in Finder
    Keys.onEscapePressed: actions.clearSelection()

    ListHeader {
        id: header
        visible: !root.grid
        height: visible ? implicitHeight : 0
        implicitHeight: 30
        anchors.left: parent.left
        anchors.right: parent.right
        sizeColumn: root.sizeColumn
        modifiedColumn: root.modifiedColumn
    }

    // Everything below the column titles: the items and the empty space.
    Item {
        id: area
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right

        // Drops on empty space land in the current folder.
        DropArea {
            anchors.fill: parent
            keys: ["text/uri-list"]
            onDropped: drop => root.handleDrop(drop, Folder.path)
        }

        // Clicks on empty space.
        TapHandler {
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onTapped: (point, button) => {
                if (band.justFinished) // the release that ends a rubber band is not a click
                    return
                root.takeFocus()
                root.actions.clearSelection()
                root.anchorRow = -1
                root.cursorRow = -1
                if (button === Qt.RightButton)
                    root.menus.openForBackground(point.scenePosition.x, point.scenePosition.y)
            }
        }

        // Rubber band, started on empty space. Cmd adds to the selection.
        DragHandler {
            id: band
            target: null
            acceptedButtons: Qt.LeftButton
            property var keep: []
            property bool justFinished: false
            // A drag that starts on an item moves files; only one that starts
            // on empty space draws the band.
            property bool onEmptySpace: false
            readonly property bool drawing: active && onEmptySpace

            onActiveChanged: {
                if (!active) {
                    justFinished = onEmptySpace
                    Qt.callLater(() => band.justFinished = false)
                    return
                }
                const press = root.contentPoint(centroid.pressPosition)
                onEmptySpace = root.flick.indexAt(press.x, press.y) < 0
                if (!onEmptySpace)
                    return
                root.takeFocus()
                keep = (centroid.modifiers & Qt.ControlModifier) ? root.actions.selectedRows.slice() : []
            }
            onCentroidChanged: {
                if (drawing)
                    root.actions.setSelection(keep.concat(root.rowsBetween(root.contentPoint(centroid.pressPosition),
                                                                           root.contentPoint(centroid.position))))
            }
        }

        // Only the view in use has the model, so only it builds items. Dragging
        // with the mouse selects or moves files and must not flick either view;
        // scrolling is done by the wheel handler below.
        ListView {
            id: list
            readonly property int rowHeight: Math.max(ViewSettings.iconSize + 8, 28)
            anchors.fill: parent
            anchors.margins: 6
            visible: !root.grid
            clip: true
            spacing: 2
            model: root.grid ? null : Folder
            focus: !root.grid
            activeFocusOnTab: true
            interactive: false

            Accessible.role: Accessible.List
            Accessible.name: qsTr("Files")

            delegate: FileRow {
                width: ListView.view.width
                iconSize: ViewSettings.iconSize
                sizeColumn: root.sizeColumn
                modifiedColumn: root.modifiedColumn
                selected: root.actions.selectedRows.includes(index)
                onPressed: (row, button, modifiers, scenePosition) => root.handlePress(row, button, modifiers, scenePosition)
                onActivated: row => root.activate(row)
                onDragRequested: (row, item) => root.startDrag(row, item)
                onDropReceived: (directory, drop) => root.handleDrop(drop, directory)
            }
        }

        GridView {
            id: gridView
            objectName: "fileGrid"
            // Icon, one line of name and padding: the side of a cell's square tile, plus the gap.
            readonly property int pitch: ViewSettings.iconSize + 50
            // As many columns as fit, sharing the width evenly.
            readonly property int columns: Math.max(1, Math.floor(width / pitch))
            anchors.fill: parent
            anchors.margins: 6
            visible: root.grid
            clip: true
            cellWidth: Math.floor(width / columns)
            cellHeight: pitch
            model: root.grid ? Folder : null
            focus: root.grid
            activeFocusOnTab: true
            interactive: false

            Accessible.role: Accessible.List
            Accessible.name: qsTr("Files")

            delegate: FileCell {
                width: GridView.view.cellWidth
                height: GridView.view.cellHeight
                iconSize: ViewSettings.iconSize
                selected: root.actions.selectedRows.includes(index)
                onPressed: (row, button, modifiers, scenePosition) => root.handlePress(row, button, modifiers, scenePosition)
                onActivated: row => root.activate(row)
                onDragRequested: (row, item) => root.startDrag(row, item)
                onDropReceived: (directory, drop) => root.handleDrop(drop, directory)
            }
        }

        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: event => root.scrollBy(event.pixelDelta.y !== 0 ? -event.pixelDelta.y : -event.angleDelta.y / 2)
        }

        Rectangle {
            objectName: "rubberBand"
            visible: band.drawing
            x: Math.min(band.centroid.pressPosition.x, band.centroid.position.x)
            y: Math.min(band.centroid.pressPosition.y, band.centroid.position.y)
            width: Math.abs(band.centroid.position.x - band.centroid.pressPosition.x)
            height: Math.abs(band.centroid.position.y - band.centroid.pressPosition.y)
            radius: 3
            color: Qt.alpha(Theme.accentBg, 0.2)
            border.width: 1
            border.color: Theme.accentBg
        }

        EmptyState {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 420)
            visible: root.flick.count === 0
        }
    }

    // A refresh rebuilds the view; keep the scroll position across it.
    property real savedContentY: 0
    Connections {
        target: Folder
        function onModelAboutToBeReset() { root.savedContentY = root.flick.contentY }
        function onModelReset() {
            root.flick.forceLayout()
            root.flick.contentY = Math.max(0, Math.min(root.savedContentY, root.flick.contentHeight - root.flick.height))
        }
        function onPathChanged() {
            root.anchorRow = -1
            root.cursorRow = -1
            root.flick.contentY = 0
        }
    }
}
