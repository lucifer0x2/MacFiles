import QtQuick
import MacFiles

// The line between two groups of sidebar rows.
Item {
    width: parent ? parent.width : 0
    height: 9

    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        x: 6
        width: parent.width - 12
        height: 1
        color: Theme.border
    }
}
