import QtQuick
import Nautilus

// Asks before the Trash is emptied: that cannot be undone.
DialogCard {
    id: root

    signal confirmed()

    title: qsTr("Empty all items from Trash?")
    onDismissed: open = false

    Text {
        width: parent.width
        text: qsTr("All items in the Trash will be permanently deleted.")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }

    Column {
        width: parent.width
        spacing: 8
        TextButton {
            objectName: "emptyTrashConfirm"
            width: parent.width
            text: qsTr("Empty Trash")
            kind: "destructive"
            onClicked: {
                root.open = false
                root.confirmed()
            }
        }
        TextButton {
            objectName: "emptyTrashCancel"
            width: parent.width
            text: qsTr("Cancel")
            onClicked: root.open = false
        }
    }
}
