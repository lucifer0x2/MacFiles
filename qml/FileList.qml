import QtQuick
import Nautilus
import Nautilus.Native

Rectangle {
    id: root

    color: Theme.viewBg

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: 6
        clip: true
        spacing: 2
        model: Folder
        currentIndex: -1

        delegate: Rectangle {
            id: row
            required property int index
            required property string name
            required property bool isDir
            required property string size
            required property string modified

            width: ListView.view.width
            height: 40
            radius: Theme.radiusRow
            color: ListView.isCurrentItem ? Theme.accentBg : hover.hovered ? Theme.hoverBg : "transparent"
            readonly property color foreground: ListView.isCurrentItem ? Theme.accentFg : Theme.viewFg
            readonly property color secondary: ListView.isCurrentItem ? Theme.accentFg : Theme.dimFg

            Accessible.role: Accessible.ListItem
            Accessible.name: name

            Behavior on color { ColorAnimation { duration: Theme.durationHover } }

            Icon {
                id: glyph
                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                name: row.isDir ? "folder" : "text-x-generic"
                symbolic: false
                size: 24
            }
            Text {
                anchors.left: glyph.right
                anchors.leftMargin: 10
                anchors.right: modifiedText.left
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                text: row.name
                color: row.foreground
                font.pixelSize: Theme.fontSize
                elide: Text.ElideMiddle
            }
            Text {
                id: modifiedText
                anchors.right: sizeText.left
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                width: 130
                text: row.modified
                color: row.secondary
                font.pixelSize: Theme.fontSize - 1
                elide: Text.ElideRight
            }
            Text {
                id: sizeText
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                width: 80
                horizontalAlignment: Text.AlignRight
                text: row.size
                color: row.secondary
                font.pixelSize: Theme.fontSize - 1
            }

            HoverHandler { id: hover }
            TapHandler {
                onTapped: list.currentIndex = row.index
                onDoubleTapped: Folder.open(row.index)
            }
        }
    }

    Text {
        anchors.centerIn: parent
        visible: list.count === 0
        text: Folder.filter ? qsTr("No results") : qsTr("Folder is empty")
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize + 4
    }

    Connections {
        target: Folder
        function onPathChanged() { list.currentIndex = -1 }
    }
}
