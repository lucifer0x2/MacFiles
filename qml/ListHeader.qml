import QtQuick
import Nautilus
import Nautilus.Native

// Column titles of the list view. A click sorts by the column; a second
// click reverses the order.
Item {
    id: root

    property int sizeColumn: 80
    property int modifiedColumn: 130

    height: 30

    component Title: Rectangle {
        id: title

        property string text
        property int key
        property bool alignRight: false

        height: 24
        anchors.verticalCenter: parent.verticalCenter
        radius: Theme.radiusRow
        color: "transparent"

        Accessible.role: Accessible.ColumnHeader
        Accessible.name: text
        Accessible.onPressAction: ViewSettings.sortByColumn(key)

        StateLayer {
            hovered: hover.hovered
            pressed: tap.pressed
        }
        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: title.alignRight ? undefined : parent.left
            anchors.right: title.alignRight ? parent.right : undefined
            anchors.leftMargin: 6
            anchors.rightMargin: 6
            spacing: 4
            layoutDirection: title.alignRight ? Qt.RightToLeft : Qt.LeftToRight

            Text {
                text: title.text
                color: Theme.dimFg
                font.pixelSize: Theme.fontSize - 1
                font.bold: true
            }
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: ViewSettings.sortKey === title.key
                name: ViewSettings.sortDescending ? "pan-down-symbolic" : "pan-up-symbolic"
                color: Theme.dimFg
            }
        }
        HoverHandler { id: hover }
        TapHandler {
            id: tap
            onTapped: ViewSettings.sortByColumn(title.key)
        }
    }

    Title {
        objectName: "sortByName"
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.right: sizeTitle.left
        anchors.rightMargin: 12
        text: qsTr("Name")
        key: 0
    }
    Title {
        id: sizeTitle
        objectName: "sortBySize"
        anchors.right: modifiedTitle.left
        width: root.sizeColumn + 6
        text: qsTr("Size")
        key: 1
        alignRight: true
    }
    Title {
        id: modifiedTitle
        objectName: "sortByModified"
        anchors.right: parent.right
        anchors.rightMargin: 18
        width: root.modifiedColumn + 6
        text: qsTr("Modified")
        key: 2
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
    }
}
