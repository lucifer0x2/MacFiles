import QtQuick
import MacFiles

// Left pane. Its header holds the native window buttons (drawn by macOS on
// the left) and the Search button on the right; there is no title.
Rectangle {
    id: root

    property real headerHeight: Theme.headerHeight
    property bool searchActive: false
    // Icons only. The header is then a strip of its own, in the header bar's
    // color and as wide as the window buttons and Search need: `headerWidth`,
    // which may reach past the sidebar's own width.
    property bool compact: false
    property real headerWidth: width
    property bool headerRaised: false // the content header shows its line
    signal searchToggled()
    signal dragStarted()
    signal zoomRequested()
    signal dropped(string directory, var drop)
    signal ejectRequested(string path)
    signal bookmarkChosen(string path)
    signal trashMenuRequested(point scenePosition)
    signal bookmarkMenuRequested(string path, point scenePosition)

    objectName: "sidebar"
    color: "transparent"

    Rectangle {
        anchors.fill: parent
        anchors.topMargin: root.compact ? root.headerHeight : 0
        color: Theme.sidebarBg
    }

    Item {
        id: header
        width: root.compact ? root.headerWidth : parent.width
        height: root.headerHeight

        Rectangle {
            anchors.fill: parent
            visible: root.compact
            color: Theme.headerbarBg
        }

        WindowDragArea {
            onDragStarted: root.dragStarted()
            onZoomRequested: root.zoomRequested()
        }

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

    // Folders dropped on the sidebar's empty part become bookmarks. The rows lie
    // above this area and take the drops meant for their own folders.
    DropArea {
        id: addArea
        anchors.fill: places
        keys: ["text/uri-list"]
        onDropped: drop => root.addBookmarks(drop)
    }

    function addBookmarks(drop) {
        const before = Bookmarks.list.length
        for (const path of App.localPaths(drop.urls))
            Bookmarks.add(path) // folders only
        if (Bookmarks.list.length > before)
            drop.accept(Qt.CopyAction) // nothing is copied or moved
        else
            drop.accepted = false
    }

    // Places, then disks, then the user's bookmarks, as upstream orders them.
    Flickable {
        id: places
        objectName: "sidebarPlaces"
        anchors.top: header.bottom
        anchors.bottom: progress.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 6
        anchors.topMargin: root.compact ? 8 : 0 // clear of the line under the header strip
        contentHeight: sections.height
        boundsBehavior: Flickable.StopAtBounds
        // Scrolls by wheel only: a drag on a row reorders bookmarks.
        interactive: false
        clip: true

        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: event => {
                const delta = event.pixelDelta.y !== 0 ? event.pixelDelta.y : event.angleDelta.y / 2
                places.contentY = Math.max(0, Math.min(Math.max(0, places.contentHeight - places.height),
                                                       places.contentY - delta))
            }
        }

        Column {
            id: sections
            width: places.width
            spacing: 2

            Repeater {
                model: App.places
                SidebarRow {
                    id: place
                    required property var modelData
                    onMenuRequested: position => {
                        if (modelData.path === Trash.path)
                            root.trashMenuRequested(place.mapToItem(null, position))
                    }
                    width: sections.width
                    icon: modelData.icon
                    text: modelData.name
                    selected: Folder.path === modelData.path
                    onClicked: Folder.path = modelData.path
                    onDropReceived: drop => root.dropped(modelData.path, drop)
                }
            }

            SidebarSeparator {}
            Repeater {
                model: Devices.list
                SidebarRow {
                    required property var modelData
                    width: sections.width
                    icon: modelData.icon
                    text: modelData.name
                    selected: Folder.path === modelData.path
                    action: modelData.ejectable && !root.compact ? "media-eject-symbolic" : ""
                    actionName: qsTr("Eject %1").arg(modelData.name)
                    onClicked: Folder.path = modelData.path
                    onActionTriggered: root.ejectRequested(modelData.path)
                    onDropReceived: drop => root.dropped(modelData.path, drop)
                }
            }

            SidebarBookmarks {
                width: sections.width
                adding: addArea.containsDrag
                onChosen: path => root.bookmarkChosen(path)
                onMenuRequested: (path, scenePosition) => root.bookmarkMenuRequested(path, scenePosition)
                onDropped: (path, drop) => root.dropped(path, drop)
            }
        }
    }

    // In compact mode a line parts the icons from the header strip above them.
    // While the view is scrolled it runs on under the whole strip, level with
    // the content header's own line, which the strip covers there.
    Rectangle {
        objectName: "sidebarHeaderLine"
        visible: root.compact
        y: root.headerHeight - 1
        width: root.headerRaised ? root.headerWidth : parent.width
        height: 1
        color: Theme.border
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
            radius: height / 2 // a pill, as libadwaita's progress bar
            color: Theme.hoverBg
            Rectangle {
                width: parent.width * FileOps.progress
                height: parent.height
                radius: height / 2
                color: Theme.accentBg
                Behavior on width { NumberAnimation { duration: Theme.durationHover } }
            }
        }
    }

    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.topMargin: root.compact ? root.headerHeight : 0
        anchors.bottom: parent.bottom
        width: 1
        color: Theme.border
    }
}
