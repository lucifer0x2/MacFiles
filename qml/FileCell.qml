import QtQuick
import Nautilus

// One cell of the grid view: a large icon or thumbnail with the name under it.
FileItem {
    id: cell

    property int iconSize: 96

    Rectangle {
        anchors.fill: parent
        anchors.margins: 3
        radius: Theme.radiusCard
        color: cell.selected ? Theme.accentBg : "transparent"
        border.width: cell.dropTarget ? 2 : 0
        border.color: Theme.accentBg

        StateLayer { hovered: cell.highlighted }
    }

    FileThumbnail {
        id: glyph
        anchors.horizontalCenter: parent.horizontalCenter
        y: 12
        iconName: cell.iconName
        thumbnail: cell.thumbnail
        size: cell.iconSize
    }
    Text {
        anchors.top: glyph.bottom
        anchors.topMargin: 6
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        text: cell.name
        color: cell.foreground
        font.pixelSize: Theme.fontSize
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WrapAtWordBoundaryOrAnywhere
        maximumLineCount: 3
        elide: Text.ElideRight
    }
}
