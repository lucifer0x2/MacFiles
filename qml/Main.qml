import QtQuick
import Nautilus
import Nautilus.Native

Window {
    id: window

    width: 980
    height: 640
    minimumWidth: 640
    minimumHeight: 360
    visible: true
    title: qsTr("Files")
    color: Theme.windowBg
    // QML draws under the title bar; macOS still draws its three window buttons.
    flags: Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint

    property bool searchActive: false
    // The native title bar is a little taller than a GNOME header bar; follow
    // it so the window buttons sit on the header's vertical center.
    property real nativeHeaderHeight: 0
    readonly property real headerHeight: Math.max(Theme.headerHeight, nativeHeaderHeight)

    Component.onCompleted: nativeHeaderHeight = App.setupMainWindow(window)

    AppMenuBar {
        onSettingsRequested: { settings.show(); settings.raise(); settings.requestActivate() }
        onSearchRequested: window.searchActive = !window.searchActive
    }

    Item {
        id: content
        anchors.fill: parent

        Sidebar {
            id: sidebar
            width: Theme.sidebarWidth
            height: parent.height
            headerHeight: window.headerHeight
            searchActive: window.searchActive
            onSearchToggled: window.searchActive = !window.searchActive
            onDragStarted: window.startSystemMove()
            onZoomRequested: App.zoom(window)
        }

        ContentHeader {
            id: header
            anchors.left: sidebar.right
            anchors.right: parent.right
            height: window.headerHeight
            searchActive: window.searchActive
            onSearchClosed: window.searchActive = false
            onDragStarted: window.startSystemMove()
            onZoomRequested: App.zoom(window)
        }

        FileList {
            anchors.left: sidebar.right
            anchors.right: parent.right
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
        }
    }

    SettingsWindow {
        id: settings
        transientParent: window
    }
}
