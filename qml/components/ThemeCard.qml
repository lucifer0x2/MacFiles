import QtQuick
import MacFiles

// One selectable theme: a miniature window in the theme's own colors, its
// name and where it comes from.
Item {
    id: root

    property string name
    property string caption
    property var preview: null // {window_bg, window_fg, headerbar_bg, sidebar_bg, accent_bg, border}; null = automatic
    property bool selected: false
    signal clicked()

    implicitWidth: 150
    implicitHeight: 142

    Accessible.role: Accessible.RadioButton
    Accessible.name: name
    Accessible.checked: selected
    Accessible.onPressAction: root.clicked()
    Accessible.onToggleAction: root.clicked() // what macOS sends to a radio button

    Rectangle {
        id: frame
        width: parent.width
        height: 96
        radius: Theme.radiusCard
        color: "transparent"
        border.width: root.selected ? 3 : 1
        border.color: root.selected ? Theme.accentBg : Theme.border
        scale: tap.pressed ? 0.97 : hover.hovered ? 1.02 : 1

        // As StateLayer: the feedback appears at once, only the return eases.
        Behavior on scale {
            enabled: !hover.hovered && !tap.pressed
            NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic }
        }

        Rectangle {
            id: mini
            anchors.fill: parent
            anchors.margins: 5
            radius: Math.max(0, frame.radius - anchors.margins) // concentric with the frame
            clip: true
            color: root.preview ? root.preview.window_bg : Theme.windowBg

            // Automatic: the window colors of the light and the dark theme it switches between.
            Rectangle {
                visible: !root.preview
                width: parent.width / 2
                height: parent.height
                radius: parent.radius
                color: ThemeManager.automaticPreview.light?.window_bg ?? Theme.windowBg
            }
            Rectangle {
                visible: !root.preview
                x: parent.width / 2
                width: parent.width / 2
                height: parent.height
                radius: parent.radius
                color: ThemeManager.automaticPreview.dark?.window_bg ?? Theme.windowBg
            }

            Rectangle {
                visible: !!root.preview
                width: parent.width * 0.32
                height: parent.height
                radius: parent.radius
                color: root.preview ? root.preview.sidebar_bg : "transparent"
            }
            Rectangle {
                visible: !!root.preview
                x: parent.width * 0.32
                width: parent.width * 0.68
                height: 18
                color: root.preview ? root.preview.headerbar_bg : "transparent"
            }
            Rectangle {
                visible: !!root.preview
                x: parent.width * 0.32 + 8
                y: 28
                width: parent.width * 0.68 - 16
                height: 12
                radius: Theme.radiusSmall
                color: root.preview ? root.preview.accent_bg : "transparent"
            }
            Rectangle {
                visible: !!root.preview
                x: parent.width * 0.32 + 8
                y: 48
                width: parent.width * 0.4
                height: 5
                radius: height / 2
                opacity: 0.5
                color: root.preview ? root.preview.window_fg : "transparent"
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
