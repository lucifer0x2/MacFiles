pragma ComponentBehavior: Bound

import QtQuick
import MacFiles

// One selectable icon theme: a few of its icons, its name and where it comes from.
Item {
    id: root

    property string name
    property string caption
    property string themeKey // IconThemes key of the theme the preview draws from
    property bool selected: false
    signal clicked()

    objectName: "iconThemeCard"
    implicitWidth: 150
    implicitHeight: 104

    Accessible.role: Accessible.RadioButton
    Accessible.name: name
    Accessible.checked: selected
    Accessible.onPressAction: root.clicked()
    Accessible.onToggleAction: root.clicked() // what macOS sends to a radio button

    Rectangle {
        id: frame
        width: parent.width
        height: 58
        radius: Theme.radiusCard
        color: Theme.cardBg
        border.width: root.selected ? 3 : 1
        border.color: root.selected ? Theme.accentBg : Theme.border
        scale: tap.pressed ? 0.97 : hover.hovered ? 1.02 : 1

        // As StateLayer: the feedback appears at once, only the return eases.
        Behavior on scale {
            enabled: !hover.hovered && !tap.pressed
            NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic }
        }

        Row {
            anchors.centerIn: parent
            spacing: 6
            Repeater {
                model: ["folder", "text-x-generic", "image-x-generic", "user-trash-symbolic"]
                Icon {
                    required property string modelData
                    anchors.verticalCenter: parent.verticalCenter
                    name: modelData
                    symbolic: modelData.endsWith("-symbolic")
                    size: symbolic ? 20 : 28
                    theme: root.themeKey
                }
            }
        }
    }

    Text {
        id: title
        anchors.top: frame.bottom
        anchors.topMargin: 8
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: root.name
        color: Theme.windowFg
        font.pixelSize: Theme.fontSize
        font.bold: root.selected
        elide: Text.ElideRight
    }
    Text {
        anchors.top: title.bottom
        anchors.topMargin: 2
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: root.caption
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize - 2
        elide: Text.ElideRight
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        onTapped: root.clicked()
    }
}
