import QtQuick
import Nautilus
import Nautilus.Native

// The user's bookmarks in the sidebar. A row can be dragged up or down to
// reorder the list, with the other rows sliding aside. While folders are dragged over the sidebar's empty part,
// `adding`, a "New bookmark" row shows where a drop puts them.
Column {
    id: root

    property bool adding: false
    signal chosen(string path)
    signal menuRequested(string path, point scenePosition)
    signal dropped(string path, var drop) // files dropped on a bookmark go into its folder

    readonly property int pitch: 36 // a row and the gap after it
    spacing: 2

    SidebarSeparator { visible: Bookmarks.list.length > 0 || root.adding }

    // The rows are placed by hand, so a drag can move them without touching
    // the list: the dragged row follows the pointer, the others slide out of
    // its way, and the new order is stored when the row has settled.
    Item {
        id: rows

        property int moving: -1 // the row being dragged, by its place in the list
        property int target: -1 // the place it would take if dropped now
        property real dragY: 0  // where the dragged row is
        property real grabY: 0  // where it was when the drag began
        readonly property int count: Bookmarks.list.length

        // Where row `index` belongs while `moving` is on its way to `target`.
        function slot(index) {
            if (moving < 0 || index === moving)
                return index
            if (index > moving && index <= target)
                return index - 1
            if (index < moving && index >= target)
                return index + 1
            return index
        }

        objectName: "bookmarkRows"
        width: parent.width
        height: Math.max(0, count * root.pitch - root.spacing)

        Repeater {
            model: Bookmarks.list
            Item {
                id: place
                required property var modelData
                required property int index
                readonly property bool dragged: rows.moving === index

                width: rows.width
                height: bookmark.height
                y: dragged ? rows.dragY : rows.slot(index) * root.pitch
                z: dragged ? 1 : 0

                // Only rows making room slide; the list itself appears in place.
                Behavior on y {
                    enabled: rows.moving >= 0 && !place.dragged
                    NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic }
                }

                // The lifted row hides what slides under it.
                Rectangle {
                    anchors.fill: parent
                    visible: place.dragged
                    radius: Theme.radiusRow
                    color: Theme.sidebarBg
                }
                SidebarRow {
                    id: bookmark
                    width: parent.width
                    icon: place.modelData.icon
                    text: place.modelData.name
                    selected: Folder.path === place.modelData.path
                    emphasized: place.dragged
                    onClicked: root.chosen(place.modelData.path)
                    onMenuRequested: position => root.menuRequested(place.modelData.path, bookmark.mapToItem(null, position))
                    onDropReceived: drop => root.dropped(place.modelData.path, drop)
                }
            }
        }

        // One handler for the whole list, not one per row: storing the new
        // order rebuilds the rows, and a handler inside a row would go with it.
        DragHandler {
            target: null
            xAxis.enabled: false
            enabled: !settle.running
            onActiveChanged: {
                if (active) {
                    const row = Math.max(0, Math.min(rows.count - 1, Math.floor(centroid.pressPosition.y / root.pitch)))
                    rows.grabY = rows.dragY = row * root.pitch
                    rows.target = rows.moving = row
                } else if (rows.moving >= 0) {
                    settle.to = rows.target * root.pitch
                    settle.start()
                }
            }
            onTranslationChanged: {
                if (!active)
                    return
                rows.dragY = Math.max(0, Math.min((rows.count - 1) * root.pitch, rows.grabY + translation.y))
                rows.target = Math.round(rows.dragY / root.pitch)
            }
        }

        // The released row glides into its place; then the order is stored.
        NumberAnimation {
            id: settle
            target: rows
            property: "dragY"
            duration: Theme.durationHover
            easing.type: Easing.OutCubic
            onFinished: {
                const from = rows.moving, to = rows.target
                rows.moving = rows.target = -1
                Bookmarks.move(from, to)
            }
        }
    }

    Rectangle {
        objectName: "newBookmarkRow"
        visible: root.adding
        width: parent.width
        height: 34
        radius: Theme.radiusRow
        color: Theme.hoverBg

        Icon {
            id: glyph
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            name: "folder-new-symbolic"
            color: Theme.sidebarFg
        }
        Text {
            anchors.left: glyph.right
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            visible: width > 0
            text: qsTr("New bookmark")
            color: Theme.sidebarFg
            font.pixelSize: Theme.fontSize
            font.weight: Theme.nameWeight
            elide: Text.ElideRight
        }
    }
}
