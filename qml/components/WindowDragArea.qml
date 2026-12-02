import QtQuick

// The empty part of a header bar works as the window's title bar: a drag moves
// the window and a double click zooms it. Declare it first in the header, so
// the header's controls lie above it. Pointer handlers also see presses over
// items on top of theirs, so presses over a control are told apart here.
Item {
    id: area

    signal dragStarted()
    signal zoomRequested()

    anchors.fill: parent

    function free(position) {
        return parent.childAt(position.x, position.y) === area
    }

    DragHandler {
        target: null
        onActiveChanged: if (active && area.free(centroid.pressPosition)) area.dragStarted()
    }
    TapHandler {
        onDoubleTapped: point => { if (area.free(point.position)) area.zoomRequested() }
    }
}
