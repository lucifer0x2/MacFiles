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
    z: 10 // over the sidebar, which is raised for its compact header
    visible: open || scrim.opacity > 0
    focus: open

    Keys.onEscapePressed: root.dismissed()

    Rectangle {
        id: scrim
        anchors.fill: parent
        color: Theme.shade
        opacity: root.open ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Theme.durationHover } }

        // MouseAreas, not pointer handlers: a handler here would also fire for
        // clicks on the card above it and close the dialog.
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            // On press: a second click soon after another one counts as a
            // double-click and would never be reported as "clicked".
            onPressed: root.dismissed()
            onWheel: wheel => wheel.accepted = true
        }
    }

    Rectangle {
        id: card
        objectName: "dialogCard"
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

        MouseArea { // clicks on the card itself do nothing
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }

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
