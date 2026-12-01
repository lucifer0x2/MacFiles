import QtQuick
import Nautilus

// Modal card over the window, in the style of an Adwaita dialog. Fill the
// parent with it; content goes in as children and is laid out in a column.
Item {
    id: root

    property bool open: false
    property string title
    default property alias content: column.data
    signal dismissed() // Escape or a click outside

    anchors.fill: parent
    visible: scrim.opacity > 0
    focus: open

    Keys.onEscapePressed: root.dismissed()

    Rectangle {
        id: scrim
        anchors.fill: parent
        color: Theme.shade
        opacity: root.open ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Theme.durationHover } }

        TapHandler { onTapped: root.dismissed() }
        WheelHandler {} // keep scrolling away from the view underneath
        HoverHandler {}
    }

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(380, parent.width - 48)
        height: column.height + 48
        radius: Theme.radiusCard
        color: Theme.popoverBg
        border.width: 1
        border.color: Theme.border
        opacity: root.open ? 1 : 0
        scale: root.open ? 1 : 0.94

        Behavior on opacity { NumberAnimation { duration: Theme.durationHover } }
        Behavior on scale { NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic } }

        TapHandler {} // clicks on the card do not dismiss

        Column {
            id: column
            x: 24
            y: 24
            width: parent.width - 48
            spacing: 14

            Text {
                width: parent.width
                text: root.title
                color: Theme.popoverFg
                font.pixelSize: Theme.fontSize + 4
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
            }
        }
    }
}
