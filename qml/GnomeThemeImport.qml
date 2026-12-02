pragma ComponentBehavior: Bound

import QtQuick
import MacFiles

// Settings: Import GNOME Theme… and what the last import did.
Column {
    id: root

    readonly property var result: ThemeImport.result

    spacing: 10

    TextButton {
        objectName: "importGnomeTheme"
        text: qsTr("Import GNOME Theme…")
        onClicked: ThemeImport.choose()
    }

    Rectangle {
        objectName: "importResult"
        visible: !!root.result.shown
        width: parent.width
        height: details.height + 28
        radius: Theme.radiusCard
        color: Theme.cardBg
        border.width: 1
        border.color: Theme.border

        Column {
            id: details
            x: 14
            y: 14
            width: parent.width - 28
            spacing: 6

            Text {
                objectName: "importTitle"
                width: parent.width
                text: root.result.title ?? ""
                color: root.result.ok ? Theme.windowFg : Theme.destructive
                font.pixelSize: Theme.fontSize
                font.bold: true
                wrapMode: Text.Wrap
            }
            Repeater {
                model: root.result.imported ?? []
                Text {
                    required property string modelData
                    width: details.width
                    text: modelData
                    color: Theme.windowFg
                    font.pixelSize: Theme.fontSize - 1
                    wrapMode: Text.Wrap
                }
            }
            Text {
                visible: (root.result.dropped ?? []).length > 0
                text: qsTr("Not imported")
                color: Theme.windowFg
                font.pixelSize: Theme.fontSize - 1
                font.bold: true
            }
            Repeater {
                model: root.result.dropped ?? []
                Text {
                    required property string modelData
                    width: details.width
                    text: modelData
                    color: Theme.dimFg
                    font.pixelSize: Theme.fontSize - 1
                    wrapMode: Text.Wrap
                }
            }
            TextButton {
                text: qsTr("Close")
                onClicked: ThemeImport.dismiss()
            }
        }
    }
}
