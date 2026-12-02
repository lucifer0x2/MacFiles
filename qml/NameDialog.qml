import QtQuick
import MacFiles

// Asks for a name: for a new folder, or to rename `path`.
DialogCard {
    id: root

    property string path: "" // empty = new folder
    // Where the new folder goes, or the folder of the item renamed: taken when
    // the dialog opens, so it does not follow the window to another folder.
    property string directory: ""
    signal accepted(string newPath)

    title: path ? qsTr("Rename") : qsTr("New Folder")
    onDismissed: open = false

    function openForRename(target) {
        path = target
        directory = target.substring(0, target.lastIndexOf("/"))
        const name = target.substring(target.lastIndexOf("/") + 1)
        field.text = name
        show()
        // Preselect the name without its extension, as Nautilus does.
        const dot = name.lastIndexOf(".")
        field.select(0, dot > 0 ? dot : name.length)
    }

    function openForNewFolder() {
        path = ""
        directory = Folder.path
        field.text = qsTr("Untitled Folder")
        show()
        field.selectAll()
    }

    function show() {
        error.text = ""
        open = true
        field.forceActiveFocus()
    }

    function accept() {
        const problem = path ? FileOps.rename(path, field.text) : FileOps.createFolder(directory, field.text)
        if (problem) {
            error.text = problem
            return
        }
        open = false
        accepted(directory + "/" + field.text)
    }

    Rectangle {
        width: parent.width
        height: 36
        radius: Theme.radiusButton
        color: Theme.hoverBg
        border.width: field.activeFocus ? 2 : 0
        border.color: error.text ? Theme.destructive : Theme.accentBg

        TextInput {
            id: field
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            verticalAlignment: TextInput.AlignVCenter
            color: Theme.popoverFg
            selectionColor: Theme.accentBg
            selectedTextColor: Theme.accentFg
            font.pixelSize: Theme.fontSize
            clip: true
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Name")
            onTextEdited: error.text = FileOps.validateName(text)
            onAccepted: root.accept()
            Keys.onEscapePressed: root.dismissed()

            HoverHandler { cursorShape: Qt.IBeamCursor }
        }
    }

    Text {
        id: error
        width: parent.width
        visible: text !== ""
        color: Theme.destructive
        font.pixelSize: Theme.fontSize - 1
        wrapMode: Text.Wrap
    }

    Row {
        anchors.right: parent.right
        spacing: 8
        TextButton {
            text: qsTr("Cancel")
            onClicked: root.open = false
        }
        TextButton {
            text: root.path ? qsTr("Rename") : qsTr("Create")
            kind: "suggested"
            enabled: error.text === ""
            onClicked: root.accept()
        }
    }
}
