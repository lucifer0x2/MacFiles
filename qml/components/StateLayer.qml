import QtQuick
import MacFiles

// Hover and pressed feedback for a control. It appears at once and only the
// fade-out is animated, so the control reacts the moment the pointer arrives.
// Selection and checked states belong to the control itself and are not
// animated at all.
Rectangle {
    id: root

    property bool hovered: false
    property bool pressed: false

    anchors.fill: parent
    radius: parent.radius
    color: pressed ? Theme.activeBg : Theme.hoverBg
    opacity: hovered || pressed ? 1 : 0

    Behavior on opacity {
        enabled: !root.hovered && !root.pressed
        NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic }
    }
}
