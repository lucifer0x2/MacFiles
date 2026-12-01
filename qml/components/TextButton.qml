import QtQuick
import Nautilus

// Text button. `kind`: "" (plain), "suggested" (accent) or "destructive".
Rectangle {
    id: root

    property string text
    property string kind: ""
    signal clicked()

    readonly property color base: kind === "suggested" ? Theme.accentBg : Theme.hoverBg
    readonly property color foreground: kind === "suggested" ? Theme.accentFg
                                      : kind === "destructive" ? Theme.destructive : Theme.windowFg

    implicitWidth: label.implicitWidth + 28
    implicitHeight: 34
    radius: Theme.radiusButton
    color: base
    opacity: enabled ? 1 : 0.5

    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.onPressAction: root.clicked()

    StateLayer {
        hovered: hover.hovered
        pressed: tap.pressed
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        color: root.foreground
        font.pixelSize: Theme.fontSize
        font.bold: true
    }

    HoverHandler { id: hover }
    TapHandler {
        id: tap
        onTapped: root.clicked()
    }
}
