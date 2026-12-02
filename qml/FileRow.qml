import QtQuick
import MacFiles

// One row of the list view: icon, name, size, modification date. A search hit
// below the searched folder names the folder that holds it under its name, as upstream.
FileItem {
    id: row

    property int iconSize: 32
    property int sizeColumn: 80
    property int modifiedColumn: 130

    height: Math.max(iconSize + 8, 28)

    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusRow
        color: row.selected ? Theme.accentBg : "transparent"
        border.width: row.dropTarget ? 2 : 0
        border.color: Theme.accentBg

        StateLayer { hovered: row.highlighted }
    }

    FileThumbnail {
        id: glyph
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        iconName: row.iconName
        thumbnail: row.thumbnail
        size: row.iconSize
    }
    Column {
        anchors.left: glyph.right
        anchors.leftMargin: 10
        anchors.right: sizeText.left
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter

        Text {
            width: parent.width
            text: row.name
            color: row.foreground
            font.pixelSize: Theme.fontSize
            font.weight: Theme.nameWeight
            elide: Text.ElideMiddle
        }
        Text {
            objectName: "locationText"
            visible: !!row.location
            width: parent.width
            text: row.location
            color: row.secondary
            font.pixelSize: Theme.fontSize - 2
            elide: Text.ElideLeft
        }
    }
    Text {
        id: sizeText
        anchors.right: modifiedText.left
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: row.sizeColumn
        horizontalAlignment: Text.AlignRight
        text: row.size
        color: row.secondary
        font.pixelSize: Theme.fontSize - 1
    }
    Text {
        id: modifiedText
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: row.modifiedColumn
        text: row.modified
        color: row.secondary
        font.pixelSize: Theme.fontSize - 1
        elide: Text.ElideRight
    }
}
