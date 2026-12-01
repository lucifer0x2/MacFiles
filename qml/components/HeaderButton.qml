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
    color: tap.pressed || checked ? Theme.activeBg : hover.hovered ? Theme.hoverBg : "transparent"
    scale: tap.pressed ? 0.96 : 1

    Accessible.role: Accessible.Button
    Accessible.name: accessibleName
    Accessible.onPressAction: root.clicked()

    Behavior on color { ColorAnimation { duration: Theme.durationHover } }
    Behavior on scale { NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic } }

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
