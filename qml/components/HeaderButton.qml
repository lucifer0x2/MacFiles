import QtQuick
import Nautilus

// Flat icon button as used in a GNOME header bar.
Rectangle {
    id: root

    property string icon
    property bool checked: false
    property color foreground: Theme.headerbarFg
    property string accessibleName
    signal clicked()

    implicitWidth: 34
    implicitHeight: 34
    radius: Theme.radiusButton
    opacity: enabled ? 1 : 0.4
    color: checked ? Theme.activeBg : "transparent"

    Accessible.role: Accessible.Button
    Accessible.name: accessibleName
    Accessible.onPressAction: root.clicked()

    StateLayer {
        hovered: hover.hovered
        pressed: tap.pressed
    }

    Icon {
        anchors.centerIn: parent
        name: root.icon
        color: root.foreground
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        onTapped: root.clicked()
    }
}
