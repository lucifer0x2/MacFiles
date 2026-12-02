import QtQuick
import MacFiles

// A check box with its label, as GTK's check button: a small rounded box that
// fills with the accent color and shows a check mark when on. It does not flip
// `checked` itself: bind it to the setting and change that on `toggled`.
Item {
    id: root

    property string text
    property bool checked: false
    property color textColor: Theme.windowFg
    signal toggled()

    implicitWidth: row.implicitWidth
    implicitHeight: Math.max(row.implicitHeight, 28)

    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.checkable: true
    Accessible.checked: checked
    Accessible.onPressAction: root.toggle()
    Accessible.onToggleAction: root.toggle() // what macOS asks a check box for

    function toggle() { toggled() }

    Row {
        id: row
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8

        Rectangle {
            id: box
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 16
            radius: Theme.radiusSmall
            color: root.checked ? Theme.accentBg : "transparent"
            border.width: root.checked ? 0 : 2
            border.color: Theme.border

            StateLayer {
                hovered: hover.hovered
                pressed: tap.pressed
            }
            Icon {
                anchors.centerIn: parent
                visible: root.checked
                name: "object-select-symbolic"
                size: 12
                color: Theme.accentFg
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            color: root.textColor
            font.pixelSize: Theme.fontSize
        }
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        onTapped: root.toggle()
    }
}
