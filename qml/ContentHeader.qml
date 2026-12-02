import QtQuick
import MacFiles

// Header bar of the content pane: Back and Forward, then the path bar or the search entry.
Rectangle {
    id: root

    property bool searchActive: false
    property bool editingLocation: false // the path bar is a text field
    property bool raised: false // the view below is scrolled: a line sets the header off from it
    property real leadingInset: 0 // its start is covered that far by the compact sidebar's header
    signal dragStarted()
    signal zoomRequested()
    signal searchClosed()
    signal locationClosed()
    signal locationRejected(string location)
    signal viewMenuRequested(real x, real y) // where the menu should open, in scene coordinates
    signal filtersRequested(real x, real y) // the search filters' top right corner, in scene coordinates
    signal viewFocusRequested() // the keyboard should go to the view

    objectName: "contentHeader"
    color: Theme.headerbarBg

    onSearchActiveChanged: {
        if (searchActive) {
            editingLocation = false
            searchField.forceActiveFocus()
        } else {
            searchField.clear()
            Folder.clearSearch()
        }
    }

    function focusSearch() {
        if (searchActive)
            searchField.forceActiveFocus()
    }

    function editLocation() {
        if (searchActive)
            searchClosed()
        editingLocation = true
        locationEntry.start()
    }

    WindowDragArea {
        onDragStarted: root.dragStarted()
        onZoomRequested: root.zoomRequested()
    }
    // What covers the start belongs to the sidebar; presses there are not this header's.
    Item {
        width: root.leadingInset
        height: parent.height
    }

    HeaderButton {
        id: backButton
        anchors.left: parent.left
        anchors.leftMargin: 6 + root.leadingInset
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

        border.width: (root.searchActive && searchField.activeFocus) || root.editingLocation ? 2 : 0
        border.color: Theme.accentBg

        PathBar {
            id: pathBar
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            visible: !root.searchActive && !root.editingLocation
        }
        // A click on the empty part of the bar turns it into a text field, as upstream.
        TapHandler {
            enabled: pathBar.visible
            onTapped: point => {
                if (!pathBar.holdsNameAt(pathBar.mapFromItem(bar, point.position).x))
                    root.editLocation()
            }
        }

        LocationEntry {
            id: locationEntry
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            visible: root.editingLocation
            onClosed: {
                root.editingLocation = false
                root.locationClosed()
            }
            onRejected: location => root.locationRejected(location)
        }

        Icon {
            id: searchIcon
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            name: "nautilus-folder-search-symbolic"
            color: Theme.dimFg
            visible: root.searchActive
        }

        TextInput {
            id: searchField
            anchors.left: searchIcon.right
            anchors.leftMargin: 8
            anchors.right: clearButton.visible ? clearButton.left : filterButton.left
            anchors.rightMargin: 4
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
            Keys.onDownPressed: root.viewFocusRequested()

            HoverHandler { cursorShape: Qt.IBeamCursor }

            Text {
                visible: !searchField.text
                text: qsTr("Search current folder")
                color: Theme.dimFg
                font.pixelSize: Theme.fontSize
            }
        }

        HeaderButton {
            id: clearButton
            objectName: "clearSearchButton"
            anchors.right: filterButton.left
            anchors.rightMargin: 2
            anchors.verticalCenter: parent.verticalCenter
            implicitWidth: 24
            implicitHeight: 24
            visible: root.searchActive && searchField.text.length > 0
            icon: "edit-clear-symbolic"
            foreground: Theme.dimFg
            accessibleName: qsTr("Clear Entry")
            onClicked: {
                searchField.clear()
                searchField.forceActiveFocus()
            }
        }

        // In the accent color while a filter narrows the search, as upstream.
        HeaderButton {
            id: filterButton
            objectName: "searchFiltersButton"
            anchors.right: parent.right
            anchors.rightMargin: 3
            anchors.verticalCenter: parent.verticalCenter
            implicitWidth: 28
            implicitHeight: 28
            radius: height / 2
            visible: root.searchActive
            icon: "nautilus-search-filters-symbolic"
            foreground: Folder.searchTypes !== 0 || Folder.searchPeriod !== 0 ? Theme.accent : Theme.headerbarFg
            accessibleName: qsTr("Filter Search Results")
            onClicked: {
                const corner = filterButton.mapToItem(null, filterButton.width, filterButton.height + 6)
                root.filtersRequested(corner.x, corner.y)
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

    // As upstream: no line while the view rests at its top.
    Rectangle {
        objectName: "headerLine"
        visible: root.raised
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
    }
}
