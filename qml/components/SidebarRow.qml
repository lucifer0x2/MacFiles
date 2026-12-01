import QtQuick
import Nautilus

Rectangle {
    id: root

    property string icon
    property string text
    property bool selected: false
    signal clicked()
    signal dropReceived(var drop)

    implicitHeight: 34
    radius: Theme.radiusRow
    color: selected ? Theme.selectedBg : "transparent"

    Accessible.role: Accessible.ListItem
    Accessible.name: text
    Accessible.onPressAction: root.clicked()

    DropArea {
        id: dropArea
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: drop => root.dropReceived(drop)
    }

    StateLayer {
        hovered: (hover.hovered || dropArea.containsDrag) && !root.selected
        pressed: tap.pressed
    }

    Icon {
        id: glyph
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        name: root.icon
        color: Theme.sidebarFg
    }

    Text {
        anchors.left: glyph.right
        anchors.leftMargin: 10
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        text: root.text
        color: Theme.sidebarFg
        font.pixelSize: Theme.fontSize
        elide: Text.ElideRight
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        onTapped: root.clicked()
    }
}
