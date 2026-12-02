import QtQuick
import MacFiles

// A toggle button of the search filter popover: an optional icon and a label,
// in the accent color while it is on (upstream's "accent" style class).
Rectangle {
    id: root

    property string text
    property string icon
    property bool active: false
    signal clicked()

    readonly property color foreground: active ? Theme.accent : Theme.popoverFg

    implicitWidth: row.implicitWidth + 24
    implicitHeight: 34
    radius: Theme.radiusButton
    color: Theme.hoverBg

    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.checkable: true
    Accessible.checked: active
    Accessible.onPressAction: root.clicked()
    Accessible.onToggleAction: root.clicked() // what macOS asks a check box for

    StateLayer {
        hovered: hover.hovered
        pressed: tap.pressed
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 8

        Icon {
            visible: !!root.icon
            anchors.verticalCenter: parent.verticalCenter
            name: root.icon
            color: root.foreground
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            color: root.foreground
            font.pixelSize: Theme.fontSize
            font.bold: true
        }
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        onTapped: root.clicked()
    }
}
