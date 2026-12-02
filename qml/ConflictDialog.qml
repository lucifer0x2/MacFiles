import QtQuick
import MacFiles

// Asks what to do when pasted items already exist in the destination.
// The answer applies to every conflicting item.
DialogCard {
    id: root

    property var names: []
    signal resolved(int policy) // 0 skip, 1 replace, 2 keep both

    title: names.length === 1 ? qsTr("\"%1\" already exists here").arg(names[0])
                              : qsTr("%1 items already exist here").arg(names.length)
    onDismissed: open = false

    function choose(policy) {
        open = false
        resolved(policy)
    }

    Text {
        width: parent.width
        text: qsTr("Replaced items are moved to the Trash.")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }

    Column {
        width: parent.width
        spacing: 8
        TextButton {
            width: parent.width
            text: qsTr("Keep Both")
            kind: "suggested"
            onClicked: root.choose(2)
        }
        TextButton {
            width: parent.width
            text: qsTr("Replace")
            kind: "destructive"
            onClicked: root.choose(1)
        }
        TextButton {
            width: parent.width
            text: qsTr("Skip")
            onClicked: root.choose(0)
        }
    }
}
