import QtQuick
import Nautilus
import Nautilus.Native

// Header bar of the content pane: Back and Forward, then the path bar or the search entry.
Rectangle {
    id: root

    property bool searchActive: false
    signal dragStarted()
    signal zoomRequested()
    signal searchClosed()
    signal viewMenuRequested(real x, real y) // where the menu should open, in scene coordinates

    color: Theme.headerbarBg

    onSearchActiveChanged: {
        if (searchActive)
            searchField.forceActiveFocus()
        else
            searchField.clear()
    }

    DragHandler {
        target: null
        onActiveChanged: if (active) root.dragStarted()
    }
    TapHandler { onDoubleTapped: root.zoomRequested() }

    HeaderButton {
        id: backButton
        anchors.left: parent.left
        anchors.leftMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        icon: "go-previous-symbolic"
        enabled: Folder.canGoBack
        accessibleName: qsTr("Back")
        onClicked: Folder.goBack()
    }

    HeaderButton {
        id: forwardButton
        anchors.left: backButton.right
        anchors.verticalCenter: parent.verticalCenter
        icon: "go-next-symbolic"
        enabled: Folder.canGoForward
        accessibleName: qsTr("Forward")
        onClicked: Folder.goForward()
    }

    Rectangle {
        id: bar
        anchors.left: forwardButton.right
        anchors.leftMargin: 6
        anchors.right: viewToggle.left
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        height: 34
        radius: Theme.radiusButton
        color: Theme.hoverBg
        clip: true // a long path must not run under the buttons
        border.width: root.searchActive && searchField.activeFocus ? 2 : 0
        border.color: Theme.accentBg

        Row {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6
            visible: !root.searchActive

            Repeater {
                model: Folder.segments.length ? Folder.segments.slice(-4) : ["/"]
                Row {
                    id: segment
                    required property string modelData
                    required property int index
                    spacing: 6
                    Text {
                        visible: segment.index > 0
                        text: "/"
                        color: Theme.dimFg
                        font.pixelSize: Theme.fontSize
                    }
                    Text {
                        text: segment.modelData
                        color: Theme.headerbarFg
                        font.pixelSize: Theme.fontSize
                        font.bold: segment.index === Math.min(Folder.segments.length, 4) - 1
                    }
                }
            }
        }

        Icon {
            id: searchIcon
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            name: "nautilus-edit-find"
            color: Theme.dimFg
            visible: root.searchActive
        }

        TextInput {
            id: searchField
            anchors.left: searchIcon.right
            anchors.leftMargin: 8
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            visible: root.searchActive
            color: Theme.headerbarFg
            selectionColor: Theme.accentBg
            selectedTextColor: Theme.accentFg
            font.pixelSize: Theme.fontSize
            clip: true
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Search current folder")
            onTextChanged: Folder.filter = text
            Keys.onEscapePressed: root.searchClosed()

            HoverHandler { cursorShape: Qt.IBeamCursor }

            Text {
                visible: !searchField.text
                text: qsTr("Search current folder")
                color: Theme.dimFg
                font.pixelSize: Theme.fontSize
            }
        }
    }

    // Shows the view a click switches to, as upstream does.
    HeaderButton {
        id: viewToggle
        objectName: "viewToggle"
        anchors.right: viewMenu.left
        anchors.verticalCenter: parent.verticalCenter
        icon: ViewSettings.grid ? "view-list-symbolic" : "view-grid-symbolic"
        accessibleName: ViewSettings.grid ? qsTr("List View") : qsTr("Grid View")
        onClicked: ViewSettings.grid = !ViewSettings.grid
    }

    HeaderButton {
        id: viewMenu
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: 24
        icon: "pan-down-symbolic"
        accessibleName: qsTr("View Options")
        onClicked: {
            const corner = viewMenu.mapToItem(null, viewMenu.width, viewMenu.height + 4)
            root.viewMenuRequested(corner.x, corner.y)
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
    }
}
