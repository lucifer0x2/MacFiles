import QtQuick
import MacFiles

// What a file has in common in every view: its data, its pointer handling and
// its state. FileRow and FileCell add the looks. Clicks, drags and drops are
// reported to the view, which owns the selection and transfer rules.
Item {
    id: item

    required property int index
    required property string name
    required property bool isDir
    required property string size
    required property string modified
    required property string filePath
    required property string iconName
    required property string thumbnail
    required property bool hidden // shown only because hidden files are
    required property string location // of a search hit: the folder that holds it, relative to the searched one

    property bool selected: false
    signal pressed(int index, int button, int modifiers, point scenePosition)
    signal activated(int index)
    signal dragRequested(int index, Item item)
    signal dropReceived(string directory, var drop)

    readonly property bool beingDragged: selected && App.dragging
    // A folder under a drag shows where the items would land.
    readonly property bool dropTarget: dropArea.containsDrag && !beingDragged
    readonly property bool highlighted: (hover.hovered || dropArea.containsDrag) && !selected
    readonly property color foreground: selected ? Theme.accentFg : Theme.viewFg
    readonly property color secondary: selected ? Theme.accentFg : Theme.dimFg

    // Dimmed while cut and while it is being dragged; a hidden file always is, as upstream.
    opacity: hidden || Clipboard.cutPaths.includes(filePath) || beingDragged ? 0.5 : 1

    Accessible.role: Accessible.ListItem
    Accessible.name: name
    Accessible.selected: selected
    Accessible.onPressAction: item.pressed(item.index, Qt.LeftButton, Qt.NoModifier, Qt.point(0, 0))

    DropArea {
        id: dropArea
        anchors.fill: parent
        enabled: item.isDir
        keys: ["text/uri-list"]
        onDropped: drop => item.dropReceived(item.filePath, drop)
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        gesturePolicy: TapHandler.ReleaseWithinBounds
        // Modifiers live on the handler's point; the event point has none.
        onTapped: (point, button) => item.pressed(item.index, button, tap.point.modifiers, point.scenePosition)
        onDoubleTapped: (point, button) => { if (button === Qt.LeftButton) item.activated(item.index) }
    }
    DragHandler {
        target: null
        acceptedButtons: Qt.LeftButton
        onActiveChanged: if (active) item.dragRequested(item.index, item)
    }
}
