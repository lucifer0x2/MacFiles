pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects
import MacFiles

// An icon by freedesktop name, from the icon theme in use (IconThemes), else
// the upstream GNOME icon in assets/icons. Symbolic icons are tinted with
// `color`, as GTK does at runtime; full-color icons (`symbolic: false`) are
// drawn as they are. The icon provider picks the renderer (AppKit for
// full-color SVGs and masks, Qt for other symbolic SVGs), see IconProvider.h.
Item {
    id: root

    property string name
    property bool symbolic: true
    property color color: Theme.windowFg
    property real size: 16
    // Which icon theme: IconThemes.currentKey, or a theme's `key` for a preview.
    property string theme: IconThemes.currentKey

    implicitWidth: size
    implicitHeight: size

    Image {
        id: image
        anchors.fill: parent
        source: root.name ? "image://icon/" + (root.symbolic ? "s/" : "c/") + root.theme + "/" + root.name : ""
        sourceSize: Qt.size(root.size * Screen.devicePixelRatio, root.size * Screen.devicePixelRatio)
        visible: !root.symbolic
        smooth: true
    }

    // Only symbolic icons are tinted; full-color ones (every file in the views)
    // build no effect at all.
    Loader {
        anchors.fill: parent
        active: root.symbolic
        sourceComponent: MultiEffect {
            source: image
            // Brightness 1 turns every opaque pixel white; colorization then
            // replaces it with `color` while keeping the icon's alpha.
            brightness: 1.0
            colorization: 1.0
            // Colorization ignores the alpha of its color; dim colors carry theirs.
            colorizationColor: Qt.rgba(root.color.r, root.color.g, root.color.b, 1)
            opacity: root.color.a
        }
    }
}
