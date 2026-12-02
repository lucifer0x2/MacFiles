import QtQuick
import MacFiles

// Short message at the bottom of a view, optionally with one action.
Rectangle {
    id: root

    property string actionText
    signal actionTriggered()

    function show(message, action) {
        label.text = message
        actionText = action || ""
        shown = true
        timer.restart()
    }

    // What the action button does, for a click and for assistive technology alike.
    function triggerAction() {
        shown = false
        actionTriggered()
    }

    property bool shown: false

    objectName: "toast"

    // The action button sits as far from the end as from the top and bottom.
    width: Math.min(row.x + row.implicitWidth + (actionText !== "" ? (height - actionButton.height) / 2 : row.x), parent.width - 32)
    height: 44
    radius: height / 2
    color: Theme.popoverBg
    border.width: 1
    border.color: Theme.border
    opacity: shown ? 1 : 0
    visible: opacity > 0
    y: parent.height - height - (shown ? 20 : 0)
    anchors.horizontalCenter: parent.horizontalCenter

    Behavior on opacity { NumberAnimation { duration: Theme.durationHover } }
    Behavior on y { NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic } }

    Timer {
        id: timer
        interval: Theme.durationToast
        onTriggered: root.shown = false
    }

    Row {
        id: row
        x: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4 // plus the button's own padding

        Text {
            id: label
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, root.parent.width - 160)
            color: Theme.popoverFg
            font.pixelSize: Theme.fontSize
            elide: Text.ElideMiddle
            Accessible.role: Accessible.AlertMessage
            Accessible.name: text
        }

        // A flat button: accent text, with the usual hover and press layer.
        Rectangle {
            id: actionButton
            objectName: "toastAction"
            anchors.verticalCenter: parent.verticalCenter
            visible: root.actionText !== ""
            implicitWidth: actionLabel.implicitWidth + 20
            implicitHeight: 30
            radius: Theme.radiusButton
            color: "transparent"

            Accessible.role: Accessible.Button
            Accessible.name: root.actionText
            Accessible.onPressAction: root.triggerAction()

            StateLayer {
                hovered: actionHover.hovered
                pressed: actionTap.pressed
            }
            Text {
                id: actionLabel
                anchors.centerIn: parent
                text: root.actionText
                color: Theme.accent
                font.pixelSize: Theme.fontSize
                font.bold: true
            }
            HoverHandler { id: actionHover }
            TapHandler {
                id: actionTap
                onTapped: root.triggerAction()
            }
        }
    }
}
