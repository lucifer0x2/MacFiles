import QtQuick
import Nautilus

// One cell of the grid view: a large icon or thumbnail with the name under it,
// on a square that shows hover, selection and drop target.
FileItem {
    id: cell

    property int iconSize: 96

    Rectangle {
        id: tile
        objectName: "cellTile"
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height) - 6
        height: width
        radius: Theme.radiusCard
        color: cell.selected ? Theme.accentBg : "transparent"
        border.width: cell.dropTarget ? 2 : 0
        border.color: Theme.accentBg

        StateLayer { hovered: cell.highlighted }
    }

    FileThumbnail {
        id: glyph
        anchors.horizontalCenter: parent.horizontalCenter
        y: tile.y + 10
        iconName: cell.iconName
        thumbnail: cell.thumbnail
        size: cell.iconSize
    }
    Text {
        anchors.top: glyph.bottom
        anchors.topMargin: 6
        objectName: "cellName"
        anchors.left: tile.left
        anchors.right: tile.right
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        text: cell.name
        color: cell.foreground
        font.pixelSize: Theme.fontSize
        font.weight: Theme.nameWeight
        horizontalAlignment: Text.AlignHCenter
        // One line; a long name keeps its start and its end with the extension.
        elide: Text.ElideMiddle
    }
}
