import QtQuick
import MacFiles

// The rubber band of the file view: a drag that starts on empty space selects
// the items the band touches, on top of the selection when Cmd is held. Its
// start is kept in content coordinates, so it stays where it began while the
// view scrolls under the pointer (the wheel turned during the drag).
// Lay it under the view's items: a drag that starts on an item moves files,
// and the item's own handler has to see the drag first.
Item {
    id: root

    required property Flickable flick
    required property FileActions actions
    // Items lie on a grid of `columns` columns, one every (pitchX, pitchY)
    // from the view's origin; the list is the case of one column.
    required property int columns
    required property real pitchX
    required property real pitchY

    readonly property bool drawing: handler.active && handler.onEmptySpace
    // The release that ends a band is not a click on empty space.
    readonly property bool justFinished: handler.justFinished
    property point start // where the band began, in content coordinates
    property var keep: [] // paths that stay selected

    signal started()

    // A point of this item in the content coordinates of the view.
    function contentPoint(point) {
        const local = mapToItem(flick, point.x, point.y)
        return Qt.point(local.x + flick.contentX, local.y + flick.contentY)
    }

    // A point in content coordinates, in this item's coordinates.
    function localPoint(point) {
        return flick.mapToItem(root, point.x - flick.contentX, point.y - flick.contentY)
    }

    // Rows of the items a rectangle touches; `a` and `b` are opposite corners
    // in content coordinates. Row `r` lies (r / columns) lines below the origin.
    function rowsBetween(cornerA, cornerB) {
        const a = Qt.point(cornerA.x - flick.originX, cornerA.y - flick.originY)
        const b = Qt.point(cornerB.x - flick.originX, cornerB.y - flick.originY)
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

    function select() {
        actions.selectRows(rowsBetween(start, contentPoint(handler.centroid.position)), keep)
    }

    DragHandler {
        id: handler
        target: null
        acceptedButtons: Qt.LeftButton
        property bool justFinished: false
        // A drag that starts on an item moves files; only one that starts on
        // empty space draws the band.
        property bool onEmptySpace: false

        onActiveChanged: {
            if (!active) {
                justFinished = onEmptySpace
                Qt.callLater(() => handler.justFinished = false)
                return
            }
            root.start = root.contentPoint(centroid.pressPosition)
            onEmptySpace = root.flick.indexAt(root.start.x, root.start.y) < 0
            if (!onEmptySpace)
                return
            root.started()
            root.keep = (centroid.modifiers & Qt.ControlModifier) ? root.actions.selectedPaths.slice() : []
            root.select()
        }
        onCentroidChanged: if (root.drawing) root.select()
    }

    // The pointer stays put while the content moves under it.
    Connections {
        target: root.flick
        enabled: root.drawing
        function onContentYChanged() { root.select() }
    }

    Rectangle {
        readonly property point corner: root.localPoint(root.start)
        objectName: "rubberBand"
        parent: root.parent // drawn over the view's items
        visible: root.drawing
        x: root.x + Math.min(corner.x, handler.centroid.position.x)
        y: root.y + Math.min(corner.y, handler.centroid.position.y)
        width: Math.abs(handler.centroid.position.x - corner.x)
        height: Math.abs(handler.centroid.position.y - corner.y)
        z: 1
        radius: Theme.radiusSmall
        color: Theme.rubberbandBg
        border.width: 1
        border.color: Theme.accentBg
    }
}
