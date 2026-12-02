pragma ComponentBehavior: Bound

import QtQuick
import MacFiles

// Context menu drawn by the app, in the style of an Adwaita popover menu, so
// it follows the theme and can show icons (native macOS menus opened through
// Qt show none). Fill the window content with it and call show().
//
// An entry is { text, icon, enabled, run } or { separator: true }; an entry
// without `enabled` can be chosen.
Item {
    id: root

    property bool open: false
    property var entries: []
    property point origin
    property int current: -1 // keyboard highlight

    anchors.fill: parent
    z: 100
    visible: open || card.opacity > 0

    function show(items, x, y) {
        entries = items
        origin = Qt.point(x, y)
        current = -1
        open = true
        forceActiveFocus()
    }

    function close() {
        open = false
    }

    function usable(entry) {
        return !!entry && !entry.separator && entry.enabled !== false
    }

    function trigger(entry) {
        if (!usable(entry))
            return
        close()
        entry.run()
    }

    // Moves the keyboard highlight to the next entry that can be chosen. With
    // nothing highlighted, Down starts at the first entry and Up at the last.
    function step(delta) {
        const count = entries.length
        const from = current >= 0 ? current : delta > 0 ? -1 : count
        for (let i = 1; i <= count; ++i) {
            const next = ((from + delta * i) % count + count) % count
            if (usable(entries[next])) {
                current = next
                return
            }
        }
    }

    Keys.onEscapePressed: close()
    Keys.onDownPressed: step(1)
    Keys.onUpPressed: step(-1)
    Keys.onReturnPressed: trigger(entries[current])

    // Any press outside the card closes the menu and goes no further.
    // It stays in place while the menu fades out, so the release of that press
    // cannot fall through to the view either.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: root.close()
        onWheel: wheel => wheel.accepted = true
    }

    Rectangle {
        id: card
        objectName: "popoverCard"
        x: Math.max(8, Math.min(root.origin.x, root.width - width - 8))
        y: Math.max(8, Math.min(root.origin.y, root.height - height - 8))
        width: 230
        height: column.height + 12
        radius: Theme.radiusCard
        color: Theme.popoverBg
        border.width: 1
        border.color: Theme.border
        opacity: root.open ? 1 : 0
        scale: root.open ? 1 : 0.96
        transformOrigin: Item.TopLeft

        Behavior on opacity { NumberAnimation { duration: Theme.durationHover } }
        Behavior on scale { NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic } }

        MouseArea { // presses on the card itself do nothing
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }

        Column {
            id: column
            x: 6
            y: 6
            width: parent.width - 12

            Repeater {
                model: root.entries

                Item {
                    id: slot
                    required property var modelData
                    required property int index
                    readonly property bool usable: root.usable(modelData)

                    width: column.width
                    height: modelData.separator ? 9 : 32

                    Rectangle {
                        visible: !!slot.modelData.separator
                        anchors.verticalCenter: slot.verticalCenter
                        x: 6
                        width: slot.width - 12
                        height: 1
                        color: Theme.border
                    }

                    Rectangle {
                        id: entryItem
                        visible: !slot.modelData.separator
                        anchors.fill: slot
                        radius: Theme.radiusRow
                        color: "transparent"
                        opacity: slot.usable ? 1 : 0.4

                        Accessible.role: Accessible.MenuItem
                        Accessible.name: slot.modelData.text ?? ""
                        Accessible.onPressAction: root.trigger(slot.modelData)

                        StateLayer {
                            hovered: slot.usable && (hover.hovered || root.current === slot.index)
                            pressed: slot.usable && tap.pressed
                        }
                        Icon {
                            id: glyph
                            x: 10
                            anchors.verticalCenter: entryItem.verticalCenter
                            name: slot.modelData.icon ?? ""
                            color: Theme.popoverFg
                        }
                        Text {
                            anchors.left: glyph.right
                            anchors.leftMargin: 10
                            anchors.right: entryItem.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: entryItem.verticalCenter
                            text: slot.modelData.text ?? ""
                            color: Theme.popoverFg
                            font.pixelSize: Theme.fontSize
                            elide: Text.ElideRight
                        }

                        HoverHandler {
                            id: hover
                            onHoveredChanged: if (hover.hovered) root.current = -1
                        }
                        TapHandler {
                            id: tap
                            enabled: slot.usable
                            onTapped: root.trigger(slot.modelData)
                        }
                    }
                }
            }
        }
    }
}
