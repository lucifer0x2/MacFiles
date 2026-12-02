import QtQuick
import Nautilus
import Nautilus.Native

// The path bar as a text field: type a location and press Return to go there.
// Escape, or a click elsewhere, leaves the folder as it is.
TextInput {
    id: entry

    signal closed()
    signal rejected(string location) // nothing exists there

    function start() {
        text = Folder.path
        forceActiveFocus()
        selectAll()
    }

    objectName: "locationEntry"
    color: Theme.headerbarFg
    selectionColor: Theme.accentBg
    selectedTextColor: Theme.accentFg
    font.pixelSize: Theme.fontSize
    verticalAlignment: TextInput.AlignVCenter
    clip: true

    Accessible.role: Accessible.EditableText
    Accessible.name: qsTr("Location")

    onAccepted: {
        if (Folder.goTo(text))
            closed()
        else
            rejected(text)
    }
    Keys.onEscapePressed: closed()
    onActiveFocusChanged: if (!activeFocus && visible) closed()

    HoverHandler { cursorShape: Qt.IBeamCursor }
}
