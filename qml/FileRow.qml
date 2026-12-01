import QtQuick
import Nautilus
import Nautilus.Native

// One row of the list view. Clicks are reported to the list, which owns the
// selection rules.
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

    readonly property color foreground: selected ? Theme.accentFg : Theme.viewFg
    readonly property color secondary: selected ? Theme.accentFg : Theme.dimFg

    height: 40
    radius: Theme.radiusRow
    color: selected ? Theme.accentBg : hover.hovered ? Theme.hoverBg : "transparent"
    opacity: Clipboard.cutPaths.includes(filePath) ? 0.5 : 1

    Accessible.role: Accessible.ListItem
    Accessible.name: name
    Accessible.selected: selected
    Accessible.onPressAction: row.pressed(row.index, Qt.LeftButton, Qt.NoModifier)

    Behavior on color { ColorAnimation { duration: Theme.durationHover } }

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

    HoverHandler { id: hover }
    TapHandler {
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        gesturePolicy: TapHandler.ReleaseWithinBounds
        onTapped: (point, button) => row.pressed(row.index, button, point.modifiers)
        onDoubleTapped: (point, button) => { if (button === Qt.LeftButton) row.activated(row.index) }
    }
}
