import QtQuick
import Nautilus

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

    property bool shown: false

    width: Math.min(row.implicitWidth + 32, parent.width - 32)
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
        interval: 5000
        onTriggered: root.shown = false
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 14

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

        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.actionText !== ""
            text: root.actionText
            color: Theme.accent
            font.pixelSize: Theme.fontSize
            font.bold: true
            Accessible.role: Accessible.Button
            Accessible.name: text
            TapHandler {
                onTapped: {
                    root.shown = false
                    root.actionTriggered()
                }
            }
        }
    }
}
