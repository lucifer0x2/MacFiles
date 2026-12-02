import QtQuick
import MacFiles

// What the file view says when it has nothing to list, and why.
Column {
    id: root

    // macOS keeps the Trash from apps without Full Disk Access.
    readonly property bool lockedTrash: !Folder.readable && Trash.holds(Folder.path)

    spacing: 12

    readonly property string folderName: Folder.crumbs.length > 0 ? Folder.crumbs[Folder.crumbs.length - 1].name : Folder.path

    // Upstream's status page for a search without hits.
    Icon {
        visible: Folder.searchActive
        anchors.horizontalCenter: parent.horizontalCenter
        name: "nautilus-folder-search-symbolic"
        size: 96
        color: Theme.dimFg
    }
    Text {
        objectName: "emptyStateText"
        width: parent.width
        text: Folder.searchActive ? qsTr("No Results Found")
            : Folder.readable ? (Trash.holds(Folder.path) ? qsTr("Trash is empty") : qsTr("Folder is empty"))
            : root.lockedTrash ? qsTr("macOS does not let this app see the Trash")
            : qsTr("This folder cannot be read")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize + 4
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }
    Text {
        visible: Folder.searchActive
        width: parent.width
        text: qsTr("No matches in “%1”").arg(root.folderName)
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }
    Text {
        visible: root.lockedTrash
        width: parent.width
        text: qsTr("Allow it under Full Disk Access in Privacy & Security, then open the app again.")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }
    TextButton {
        visible: root.lockedTrash
        anchors.horizontalCenter: parent.horizontalCenter
        text: qsTr("Open Privacy Settings")
        onClicked: Trash.openPrivacySettings()
    }
}
