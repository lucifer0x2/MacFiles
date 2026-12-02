import QtQuick
import MacFiles

// What Full Disk Access does and how to turn it on: the body of the guide shown
// at start (FullDiskAccessDialog.qml) and of its section in Settings.
Column {
    id: root

    property color textColor: Theme.windowFg
    property int alignment: Text.AlignLeft
    // Set once the user asked to check again, so a result that has not changed
    // is answered too.
    property bool checkedAgain: false

    spacing: 12

    Text {
        width: parent.width
        text: DiskAccess.fullDiskAccess
              ? qsTr("Full Disk Access is on. Every folder and disk opens without asking.")
              : qsTr("With Full Disk Access, the app opens every folder without asking, including Desktop, Documents, Downloads, other disks and the Trash. Without it, macOS asks for each of them.")
        color: root.textColor
        font.pixelSize: Theme.fontSize
        horizontalAlignment: root.alignment
        wrapMode: Text.Wrap
    }
    Text {
        visible: !DiskAccess.fullDiskAccess
        width: parent.width
        text: qsTr("Apps cannot ask for it. Open System Settings, turn the app on under Privacy & Security ▸ Full Disk Access, then come back.")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize
        horizontalAlignment: root.alignment
        wrapMode: Text.Wrap
    }
    Text {
        objectName: "fullDiskAccessStillOff"
        visible: root.checkedAgain && !DiskAccess.fullDiskAccess
        width: parent.width
        text: qsTr("Full Disk Access is still off. If you have just turned it on, quit the app and open it again.")
        color: Theme.destructive
        font.pixelSize: Theme.fontSize
        horizontalAlignment: root.alignment
        wrapMode: Text.Wrap
    }
}
