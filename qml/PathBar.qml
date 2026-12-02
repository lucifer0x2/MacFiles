import QtQuick
import Nautilus
import Nautilus.Native

// The folders of the current path, in one line; a click on one goes there. A
// path wider than the bar first shortens its names with an ellipsis in their
// middle, from the left: a name gives up room only when every name before it
// is down to the minimum. When that is not enough the line scrolls; it rests
// at its end, on the current folder.
Item {
    id: bar

    readonly property var crumbs: Folder.crumbs
    readonly property int minimumWidth: 64 // of a shortened name
    property var widths: [] // of the names, by crumb
    readonly property real overflow: Math.max(0, row.width - width)
    property real back: 0 // how far the line is scrolled back from its end

    objectName: "pathCrumbs"
    clip: true

    onCrumbsChanged: back = 0
    onWidthChanged: layout()

    // True when a name, not the empty rest of the bar, lies at `x`.
    function holdsNameAt(x) {
        return x >= row.x && x < row.x + row.width
    }

    function layout() {
        const items = []
        let excess = row.leftPadding + row.rightPadding + row.spacing * (repeater.count - 1) - width
        for (let i = 0; i < repeater.count; ++i) {
            const item = repeater.itemAt(i)
            if (!item)
                return // still being created
            items.push(item)
            excess += item.fixedWidth + item.naturalWidth
        }
        widths = items.map(item => {
            const spare = item.naturalWidth - Math.min(item.naturalWidth, minimumWidth)
            const cut = Math.max(0, Math.min(excess, spare))
            excess -= cut
            return item.naturalWidth - cut
        })
    }

    Row {
        id: row
        x: Math.min(bar.back, bar.overflow) - bar.overflow
        anchors.verticalCenter: parent.verticalCenter
        // Room for the hover shape of the first and the last name.
        leftPadding: 4
        rightPadding: 4
        spacing: 6

        Repeater {
            id: repeater
            model: bar.crumbs
            Row {
                id: crumb
                required property var modelData
                required property int index
                readonly property bool current: index === bar.crumbs.length - 1
                readonly property real naturalWidth: Math.ceil(name.implicitWidth)
                readonly property real fixedWidth: separator.visible ? separator.width + spacing : 0

                spacing: 6
                onNaturalWidthChanged: Qt.callLater(bar.layout)
                Component.onCompleted: Qt.callLater(bar.layout)

                Text {
                    id: separator
                    visible: crumb.index > 0
                    text: "/"
                    color: Theme.dimFg
                    font.pixelSize: Theme.fontSize
                }
                Text {
                    id: name
                    objectName: "pathSegment"
                    width: bar.widths[crumb.index] ?? crumb.naturalWidth
                    text: crumb.modelData.name
                    color: Theme.headerbarFg
                    font.pixelSize: Theme.fontSize
                    font.bold: crumb.current
                    elide: Text.ElideMiddle // start and end tell names apart

                    Accessible.role: Accessible.Button
                    Accessible.name: text
                    Accessible.onPressAction: Folder.path = crumb.modelData.path

                    Rectangle {
                        z: -1
                        anchors.fill: parent
                        anchors.margins: -4
                        radius: Theme.radiusButton
                        color: "transparent"
                        StateLayer {
                            hovered: hover.hovered && !crumb.current
                            pressed: tap.pressed && !crumb.current
                        }
                    }
                    HoverHandler { id: hover }
                    TapHandler {
                        id: tap
                        onTapped: Folder.path = crumb.modelData.path
                    }
                }
            }
        }
    }

    // The wheel's up and down move the line sideways, as its left and right do.
    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            const pixels = event.pixelDelta.y || event.pixelDelta.x
            const delta = pixels || (event.angleDelta.y || event.angleDelta.x) / 2
            bar.back = Math.max(0, Math.min(bar.overflow, Math.min(bar.back, bar.overflow) + delta))
        }
    }
}
