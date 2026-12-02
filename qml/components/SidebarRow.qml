import QtQuick
import MacFiles

// One place in the sidebar. `action` names an icon for a button at the row's
// end, such as Eject.
Rectangle {
    id: root

    property string icon
    property string text
    property bool selected: false
    property bool emphasized: false // e.g. while it is being dragged to another place
    property string action
    property string actionName // for accessibility
    signal clicked()
    signal actionTriggered()
    signal menuRequested(point position) // right click, in the row's coordinates
    signal dropReceived(var drop)

    objectName: "sidebarRow"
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
        hovered: (hover.hovered || dropArea.containsDrag || root.emphasized) && !root.selected
        // A press on the action button is the button's, not the row's.
        pressed: tap.pressed && !actionButton.pressed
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
        anchors.right: actionButton.visible ? actionButton.left : parent.right
        anchors.rightMargin: actionButton.visible ? 4 : 10
        anchors.verticalCenter: parent.verticalCenter
        visible: width > 0 // none when the sidebar shows icons only
        text: root.text
        color: Theme.sidebarFg
        font.pixelSize: Theme.fontSize
        font.weight: Theme.nameWeight
        elide: Text.ElideRight
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        // A handler also sees presses over the button above it.
        onTapped: point => { if (!actionButton.visible || point.position.x < actionButton.x) root.clicked() }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => root.menuRequested(point.position)
    }

    HeaderButton {
        id: actionButton
        objectName: "rowAction"
        visible: root.action !== ""
        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: 26
        implicitHeight: 26
        icon: root.action
        foreground: Theme.sidebarFg
        accessibleName: root.actionName
        onClicked: root.actionTriggered()
    }
}
