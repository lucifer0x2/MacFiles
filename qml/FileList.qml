import QtQuick
import Nautilus
import Nautilus.Native

// List view of the current folder: selection by mouse, rubber band and
// keyboard, drag and drop, and the context menus.
Rectangle {
    id: root

    required property FileActions actions
    property int anchorRow: -1 // where a Shift range starts
    property int cursorRow: -1 // the row keyboard navigation moves from

    readonly property int rowPitch: 42 // row height plus spacing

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
            menus.openForSelection()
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

    // Dragging a row drags the whole selection; an unselected row becomes it.
    function startDrag(row, item, grabPoint) {
        if (!actions.isSelected(row)) {
            actions.selectOnly(row)
            anchorRow = row
        }
        App.startFileDrag(item, actions.selectedPaths, grabPoint)
    }

    // Items dragged inside the app move, or copy with Option held. Items
    // coming from another app are always copied, never moved out from under it.
    function handleDrop(drop, directory) {
        const internal = drop.formats.includes(App.internalDragFormat())
        const paths = App.localPaths(drop.urls)
        const copy = !internal || drop.proposedAction === Qt.CopyAction
        if (paths.length === 0 || paths.includes(directory) || (internal && !copy && directory === Folder.path)) {
            drop.accepted = false
            return
        }
        drop.accept(copy ? Qt.CopyAction : Qt.MoveAction)
        actions.transferTo(paths, !copy, directory)
    }

    function scrollBy(pixels) {
        const limit = Math.max(0, list.contentHeight - list.height)
        list.contentY = Math.max(0, Math.min(limit, list.contentY + pixels))
    }

    FileMenus {
        id: menus
        actions: root.actions
    }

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
            list.forceActiveFocus()
            root.actions.clearSelection()
            root.anchorRow = -1
            root.cursorRow = -1
            if (button === Qt.RightButton)
                menus.openForBackground()
        }
    }

    // Rubber band, started on empty space. Cmd adds to the selection.
    DragHandler {
        id: band
        target: null
        acceptedButtons: Qt.LeftButton
        property var keep: []
        property bool justFinished: false
        // A drag that starts on a row moves files; only one that starts on
        // empty space draws the band.
        property bool onEmptySpace: false
        readonly property bool drawing: active && onEmptySpace

        onActiveChanged: {
            if (!active) {
                justFinished = onEmptySpace
                Qt.callLater(() => band.justFinished = false)
                return
            }
            onEmptySpace = list.indexAt(centroid.pressPosition.x - list.x,
                                        centroid.pressPosition.y - list.y + list.contentY) < 0
            if (!onEmptySpace)
                return
            list.forceActiveFocus()
            keep = (centroid.modifiers & Qt.ControlModifier) ? root.actions.selectedRows.slice() : []
        }
        onCentroidChanged: {
            if (!drawing)
                return
            // Band edges in list content coordinates.
            const top = Math.min(centroid.pressPosition.y, centroid.position.y) - list.y + list.contentY
            const bottom = Math.max(centroid.pressPosition.y, centroid.position.y) - list.y + list.contentY
            const first = Math.max(0, Math.floor(top / root.rowPitch))
            const last = Math.min(list.count - 1, Math.floor(bottom / root.rowPitch))
            if (bottom < 0 || first > last)
                root.actions.setSelection(keep)
            else
                root.actions.selectRange(first, last, keep)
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
        // Dragging with the mouse selects or moves files; it must not flick
        // the view. Scrolling is done by the wheel handler below.
        interactive: false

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
            onDragRequested: (row, item, grabPoint) => root.startDrag(row, item, grabPoint)
            onDropReceived: (directory, drop) => root.handleDrop(drop, directory)
        }

        Keys.onUpPressed: event => root.moveCursor(-1, event.modifiers & Qt.ShiftModifier)
        Keys.onDownPressed: event => root.moveCursor(1, event.modifiers & Qt.ShiftModifier)
        Keys.onReturnPressed: root.actions.rename() // Return renames, as in Finder
        Keys.onEscapePressed: root.actions.clearSelection()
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

    Text {
        anchors.centerIn: parent
        visible: list.count === 0
        text: Folder.filter ? qsTr("No results") : qsTr("Folder is empty")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize + 4
    }

    // A refresh rebuilds the list; keep the scroll position across it.
    property real savedContentY: 0
    Connections {
        target: Folder
        function onModelAboutToBeReset() { root.savedContentY = list.contentY }
        function onModelReset() {
            list.forceLayout()
            list.contentY = Math.max(0, Math.min(root.savedContentY, list.contentHeight - list.height))
        }
        function onPathChanged() {
            root.anchorRow = -1
            root.cursorRow = -1
            list.contentY = 0
        }
    }
}
