import QtQuick
import QtQuick.Effects
import Nautilus

// An upstream GNOME icon from assets/icons, by file name without ".svg".
// Symbolic icons are tinted with `color`, as GTK does at runtime; full-color
// icons (`symbolic: false`) are drawn as they are, by the icon provider.
Item {
    id: root

    property string name
    property bool symbolic: true
    property color color: Theme.windowFg
    property real size: 16

    implicitWidth: size
    implicitHeight: size

    Image {
        id: image
        anchors.fill: parent
        source: !root.name ? "" : root.symbolic ? "qrc:/icons/" + root.name + ".svg" : "image://icon/" + root.name
        sourceSize: Qt.size(root.size * Screen.devicePixelRatio, root.size * Screen.devicePixelRatio)
        visible: !root.symbolic
        smooth: true
    }

    MultiEffect {
        anchors.fill: parent
        source: image
        visible: root.symbolic
        // Brightness 1 turns every opaque pixel white; colorization then
        // replaces it with `color` while keeping the icon's alpha.
        brightness: 1.0
        colorization: 1.0
        colorizationColor: root.color
    }
}
