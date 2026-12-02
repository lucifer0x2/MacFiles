pragma ComponentBehavior: Bound

import QtQuick
import MacFiles

// The current folder as a list or a grid (ViewSettings.grid). Both share what
// is here: selection by mouse and keyboard, the rubber band, drops and the
// context menus. Items report their model row; FileActions keeps the
// selection, the Shift anchor and the keyboard cursor by path.
Rectangle {
    id: root

    required property FileActions actions
    required property FileMenus menus

    // Geometry of the view in use: items lie on a grid of `columns` columns
    // with one item every (pitchX, pitchY) in content coordinates.
    readonly property bool grid: ViewSettings.grid
    readonly property Flickable flick: grid ? gridView : list
    readonly property bool scrolled: flick.contentY > flick.originY // not at its top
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
        const row = actions.moveCursor(delta, extend)
        if (row >= 0)
            flick.positionViewAtIndex(row, grid ? GridView.Contain : ListView.Contain)
    }

    function handlePress(row, button, modifiers, scenePosition) {
        takeFocus()
        if (button === Qt.RightButton) {
            actions.grab(row)
            menus.openForSelection(scenePosition.x, scenePosition.y)
        } else {
            actions.click(row, modifiers)
        }
    }

    function activate(row) {
        actions.selectOnly(row)
        actions.openSelection()
    }

    // Dragging an item drags the whole selection; an unselected item becomes it.
    function startDrag(row, item) {
        actions.grab(row)
        App.startFileDrag(item, actions.selectedPaths)
    }

    // The content starts at `originY`, not at 0: rows inserted above the rows in
    // sight (search hits arriving) move the origin so that what is shown stays put.
    function scrollBy(pixels) {
        const top = flick.originY
        const bottom = top + Math.max(0, flick.contentHeight - flick.height)
        flick.contentY = Math.max(top, Math.min(bottom, flick.contentY + pixels))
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
            onDropped: drop => root.actions.dropInto(drop, Folder.path)
        }

        // Clicks on empty space.
        TapHandler {
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onTapped: (point, button) => {
                if (band.justFinished)
                    return
                root.takeFocus()
                root.actions.clearSelection()
                if (button === Qt.RightButton)
                    root.menus.openForBackground(point.scenePosition.x, point.scenePosition.y)
            }
        }

        RubberBand {
            id: band
            anchors.fill: parent
            flick: root.flick
            actions: root.actions
            columns: root.columns
            pitchX: root.pitchX
            pitchY: root.pitchY
            onStarted: root.takeFocus()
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
            reuseItems: true // items scrolled away serve the rows coming into sight
            focus: !root.grid
            activeFocusOnTab: true
            interactive: false

            Accessible.role: Accessible.List
            Accessible.name: qsTr("Files")

            delegate: FileRow {
                id: row
                width: ListView.view.width
                iconSize: ViewSettings.iconSize
                sizeColumn: root.sizeColumn
                modifiedColumn: root.modifiedColumn
                selected: root.actions.selectedSet.has(row.filePath)
                onPressed: (index, button, modifiers, scenePosition) => root.handlePress(index, button, modifiers, scenePosition)
                onActivated: index => root.activate(index)
                onDragRequested: (index, item) => root.startDrag(index, item)
                onDropReceived: (directory, drop) => root.actions.dropInto(drop, directory)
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
            reuseItems: true
            focus: root.grid
            activeFocusOnTab: true
            interactive: false

            Accessible.role: Accessible.List
            Accessible.name: qsTr("Files")

            delegate: FileCell {
                id: cell
                width: GridView.view.cellWidth
                height: GridView.view.cellHeight
                iconSize: ViewSettings.iconSize
                selected: root.actions.selectedSet.has(cell.filePath)
                onPressed: (index, button, modifiers, scenePosition) => root.handlePress(index, button, modifiers, scenePosition)
                onActivated: index => root.activate(index)
                onDragRequested: (index, item) => root.startDrag(index, item)
                onDropReceived: (directory, drop) => root.actions.dropInto(drop, directory)
            }
        }

        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: event => root.scrollBy(event.pixelDelta.y !== 0 ? -event.pixelDelta.y : -event.angleDelta.y / 2)
        }

        EmptyState {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 420)
            // While the first hits are being looked for, the searching bar says so instead.
            visible: root.flick.count === 0 && !(Folder.searchActive && Folder.searching)
        }
    }

    // A refresh rebuilds the view, which then starts at its top; keep the
    // scroll position across it. The view may take the model's reset after
    // this file does: laying it out then would make items for rows the model
    // no longer has. The view reports its count once it has rebuilt itself,
    // on every reset, so the position is put back from there.
    property real savedContentY: 0
    property bool restorePending: false

    function restoreScroll(view) {
        if (!restorePending || view !== flick)
            return
        restorePending = false
        flick.forceLayout()
        flick.contentY = flick.originY + Math.max(0, Math.min(savedContentY, flick.contentHeight - flick.height))
    }

    Connections {
        target: Folder
        function onModelAboutToBeReset() {
            root.savedContentY = root.flick.contentY - root.flick.originY
            root.restorePending = true
        }
        function onPathChanged() {
            root.restorePending = false
            root.flick.contentY = root.flick.originY
        }
    }
    Connections {
        target: list
        function onCountChanged() { root.restoreScroll(list) }
    }
    Connections {
        target: gridView
        function onCountChanged() { root.restoreScroll(gridView) }
    }
}
