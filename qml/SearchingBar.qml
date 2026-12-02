import QtQuick
import MacFiles

// Upstream's floating bar in the view's bottom right corner while subfolders
// are still being searched. It waits a moment, so a quick search shows none.
Rectangle {
    id: root

    property bool shown: false

    objectName: "searchingBar"
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    anchors.margins: 8
    width: label.implicitWidth + 24
    height: 32
    radius: Theme.radiusButton
    color: Theme.popoverBg
    border.width: 1
    border.color: Theme.border
    opacity: shown ? 1 : 0
    visible: opacity > 0

    Behavior on opacity { NumberAnimation { duration: Theme.durationHover } }

    Timer {
        interval: 200
        running: Folder.searchActive && Folder.searching
        onTriggered: root.shown = true
    }
    Connections {
        target: Folder
        function onSearchingChanged() { if (!Folder.searching) root.shown = false }
        function onSearchActiveChanged() { if (!Folder.searchActive) root.shown = false }
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: qsTr("Searching…")
        color: Theme.popoverFg
        font.pixelSize: Theme.fontSize
    }
}
