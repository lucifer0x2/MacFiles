import QtQuick
import Nautilus
import Nautilus.Native

// Left pane. Its header holds the native window buttons (drawn by macOS on
// the left) and the Search button on the right; there is no title.
Rectangle {
    id: root

    property real headerHeight: Theme.headerHeight
    property bool searchActive: false
    signal searchToggled()
    signal dragStarted()
    signal zoomRequested()
    signal dropped(string directory, var drop)

    color: Theme.sidebarBg

    Item {
        id: header
        width: parent.width
        height: root.headerHeight

        DragHandler {
            target: null
            onActiveChanged: if (active) root.dragStarted()
        }
        TapHandler { onDoubleTapped: root.zoomRequested() }

        HeaderButton {
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            icon: "nautilus-edit-find"
            foreground: Theme.sidebarFg
            checked: root.searchActive
            accessibleName: qsTr("Search")
            onClicked: root.searchToggled()
        }
    }

    ListView {
        anchors.top: header.bottom
        anchors.bottom: progress.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 6
        anchors.topMargin: 0
        spacing: 2
        clip: true
        model: App.places

        delegate: SidebarRow {
            required property var modelData
            width: ListView.view.width
            icon: modelData.icon
            text: modelData.name
            selected: Folder.path === modelData.path
            onClicked: Folder.path = modelData.path
            onDropReceived: drop => root.dropped(modelData.path, drop)
        }
    }

    // Running file operation.
    Item {
        id: progress
        anchors.bottom: parent.bottom
        width: parent.width
        height: FileOps.busy ? 52 : 0
        clip: true
        Behavior on height { NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic } }

        Text {
            x: 16
            y: 10
            width: parent.width - 32
            text: FileOps.status
            color: Theme.sidebarFg
            font.pixelSize: Theme.fontSize - 1
            elide: Text.ElideRight
        }
        Rectangle {
            x: 16
            y: 32
            width: parent.width - 32
            height: 6
            radius: 3
            color: Theme.hoverBg
            Rectangle {
                width: parent.width * FileOps.progress
                height: parent.height
                radius: 3
                color: Theme.accentBg
                Behavior on width { NumberAnimation { duration: 100 } }
            }
        }
    }

    Rectangle {
        anchors.right: parent.right
        width: 1
        height: parent.height
        color: Theme.border
    }
}
