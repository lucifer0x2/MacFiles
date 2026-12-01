import QtQuick
import Nautilus
import Nautilus.Native

// One row of the list view. Clicks, drags and drops are reported to the list,
// which owns the selection and transfer rules.
Rectangle {
    id: row

    required property int index
    required property string name
    required property bool isDir
    required property string size
    required property string modified
    required property string filePath

    property bool selected: false
    signal pressed(int index, int button, int modifiers)
    signal activated(int index)
    signal dragRequested(int index, Item item, point grabPoint)
    signal dropReceived(string directory, var drop)

    readonly property color foreground: selected ? Theme.accentFg : Theme.viewFg
    readonly property color secondary: selected ? Theme.accentFg : Theme.dimFg

    height: 40
    radius: Theme.radiusRow
    color: selected ? Theme.accentBg : "transparent"
    // Dimmed while cut, and while it is being dragged.
    opacity: Clipboard.cutPaths.includes(filePath) || beingDragged ? 0.5 : 1
    // A folder under a drag shows where the items would land.
    readonly property bool beingDragged: selected && App.dragging
    border.width: dropArea.containsDrag && !beingDragged ? 2 : 0
    border.color: Theme.accentBg

    Accessible.role: Accessible.ListItem
    Accessible.name: name
    Accessible.selected: selected
    Accessible.onPressAction: row.pressed(row.index, Qt.LeftButton, Qt.NoModifier)

    StateLayer { hovered: (hover.hovered || dropArea.containsDrag) && !row.selected }

    Icon {
        id: glyph
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        name: row.isDir ? "folder" : "text-x-generic"
        symbolic: false
        size: 24
    }
    Text {
        anchors.left: glyph.right
        anchors.leftMargin: 10
        anchors.right: modifiedText.left
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: row.name
        color: row.foreground
        font.pixelSize: Theme.fontSize
        elide: Text.ElideMiddle
    }
    Text {
        id: modifiedText
        anchors.right: sizeText.left
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: 130
        text: row.modified
        color: row.secondary
        font.pixelSize: Theme.fontSize - 1
        elide: Text.ElideRight
    }
    Text {
        id: sizeText
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: 80
        horizontalAlignment: Text.AlignRight
        text: row.size
        color: row.secondary
        font.pixelSize: Theme.fontSize - 1
    }

    DropArea {
        id: dropArea
        anchors.fill: parent
        enabled: row.isDir
        keys: ["text/uri-list"]
        onDropped: drop => row.dropReceived(row.filePath, drop)
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        gesturePolicy: TapHandler.ReleaseWithinBounds
        // Modifiers live on the handler's point; the event point has none.
        onTapped: (point, button) => row.pressed(row.index, button, tap.point.modifiers)
        onDoubleTapped: (point, button) => { if (button === Qt.LeftButton) row.activated(row.index) }
    }
    DragHandler {
        target: null
        acceptedButtons: Qt.LeftButton
        // Where the row was grabbed, so the drag image stays put under the pointer.
        onActiveChanged: if (active) row.dragRequested(row.index, row, centroid.pressPosition)
    }
}
