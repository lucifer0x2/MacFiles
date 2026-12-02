pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects
import MacFiles

// An upstream GNOME icon from assets/icons, by file name without ".svg".
// Symbolic icons are tinted with `color`, as GTK does at runtime; full-color
// icons (`symbolic: false`) are drawn as they are, by the icon provider
// (AppKit). Qt's SVG renderer draws masks wrong, so symbolic icons that use
// them go through the provider too; AppKit in turn draws nothing of the GTK
// "grappa" icons (nautilus-edit-find), which Qt draws well.
Item {
    id: root

    property string name
    property bool symbolic: true
    property color color: Theme.windowFg
    property real size: 16
    // Symbolic icons with masks: run `grep -l "<mask" assets/icons/*-symbolic.svg`.
    readonly property var masked: ["nautilus-search-filters-symbolic"]

    implicitWidth: size
    implicitHeight: size

    Image {
        id: image
        anchors.fill: parent
        source: !root.name ? "" : root.symbolic && !root.masked.includes(root.name) ? "qrc:/icons/" + root.name + ".svg"
                                                                             : "image://icon/" + root.name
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
