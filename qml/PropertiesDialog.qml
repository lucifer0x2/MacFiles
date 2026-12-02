import QtQuick
import MacFiles

// What is known about the selected items, or about the current folder: the
// Properties window of upstream, as a card over the window.
DialogCard {
    id: root

    function show(paths) {
        details.paths = paths
        open = true
    }

    title: details.title
    onDismissed: open = false
    // Stops a count still running and keeps what is shown, so the card does
    // not go blank while it fades out. show() sets new paths, which restarts.
    onOpenChanged: if (!open) details.cancel()

    ItemProperties { id: details }

    FileThumbnail {
        anchors.horizontalCenter: parent.horizontalCenter
        visible: details.iconName !== ""
        iconName: details.iconName
        thumbnail: details.thumbnail
        size: 64
    }

    Column {
        width: parent.width
        spacing: 6

        Repeater {
            model: [
                { label: qsTr("Type"), value: details.kind },
                { label: qsTr("Contents"), value: details.contents },
                { label: qsTr("Size"), value: details.size },
                { label: qsTr("Width"), value: details.imageWidth },
                { label: qsTr("Height"), value: details.imageHeight },
                { label: qsTr("Parent Folder"), value: details.location },
                { label: qsTr("Modified"), value: details.modified },
                { label: qsTr("Created"), value: details.created },
                { label: qsTr("Accessed"), value: details.accessed },
                { label: qsTr("Access"), value: details.access },
            ]
            Row {
                id: line
                required property var modelData
                visible: modelData.value !== ""
                width: parent.width
                spacing: 12

                Text {
                    width: 104
                    text: line.modelData.label
                    color: Theme.dimFg
                    font.pixelSize: Theme.fontSize
                    horizontalAlignment: Text.AlignRight
                }
                Text {
                    objectName: "property" + line.modelData.label.replace(" ", "")
                    width: parent.width - 116
                    text: line.modelData.value
                    color: Theme.popoverFg
                    font.pixelSize: Theme.fontSize
                    wrapMode: Text.WrapAnywhere
                    maximumLineCount: 3
                    elide: Text.ElideMiddle
                }
            }
        }
    }

    TextButton {
        objectName: "propertiesClose"
        width: parent.width
        text: qsTr("Close")
        onClicked: root.open = false
    }
}
