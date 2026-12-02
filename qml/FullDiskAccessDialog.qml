import QtQuick
import MacFiles

// The guide to Full Disk Access offered when the app starts without it
// (DiskAccess.takeStartupGuide). It closes by itself once access is on.
DialogCard {
    id: root

    signal granted()

    title: qsTr("Allow Full Disk Access")
    onDismissed: open = false
    onOpenChanged: if (open) guide.checkedAgain = false

    Connections {
        target: DiskAccess
        function onFullDiskAccessChanged() {
            if (root.open && DiskAccess.fullDiskAccess) {
                root.open = false
                root.granted()
            }
        }
    }

    FullDiskAccessGuide {
        id: guide
        width: parent.width
        textColor: Theme.popoverFg
        alignment: Text.AlignHCenter
    }

    CheckButton {
        objectName: "fullDiskAccessDontShow"
        anchors.horizontalCenter: parent.horizontalCenter
        text: qsTr("Do not show this again")
        textColor: Theme.popoverFg
        checked: !DiskAccess.guideAtStart
        onToggled: DiskAccess.guideAtStart = !DiskAccess.guideAtStart
    }

    Column {
        width: parent.width
        spacing: 8
        TextButton {
            objectName: "fullDiskAccessOpenSettings"
            width: parent.width
            text: qsTr("Open System Settings")
            kind: "suggested"
            onClicked: DiskAccess.openSettings()
        }
        TextButton {
            objectName: "fullDiskAccessCheck"
            width: parent.width
            text: qsTr("Check Again")
            onClicked: {
                DiskAccess.check()
                guide.checkedAgain = true
            }
        }
        TextButton {
            objectName: "fullDiskAccessClose"
            width: parent.width
            text: qsTr("Not Now")
            onClicked: root.open = false
        }
    }
}
