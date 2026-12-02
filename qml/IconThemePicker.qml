pragma ComponentBehavior: Bound

import QtQuick
import MacFiles

// Settings: the icon theme. Automatic takes the icon theme the color theme
// names (when installed), else Adwaita; a theme picked here wins over that.
Column {
    id: root

    spacing: 16

    Text {
        text: qsTr("Icons")
        color: Theme.windowFg
        font.pixelSize: Theme.fontSize + 5
        font.bold: true
    }

    Flow {
        width: parent.width
        spacing: 16

        IconThemeCard {
            name: qsTr("Automatic")
            caption: IconThemes.automaticName !== "Adwaita" ? qsTr("From the theme: %1").arg(IconThemes.automaticName)
                                                            : qsTr("From the theme, else Adwaita")
            themeKey: IconThemes.automaticKey
            selected: IconThemes.selection === ""
            onClicked: IconThemes.selection = ""
        }

        IconThemeCard {
            name: "Adwaita"
            caption: qsTr("Built-in")
            themeKey: IconThemes.adwaitaKey
            selected: IconThemes.selection === "Adwaita"
            onClicked: IconThemes.selection = "Adwaita"
        }

        Repeater {
            model: IconThemes.themes
            IconThemeCard {
                required property var modelData
                name: modelData.name
                caption: modelData.comment || qsTr("Installed")
                themeKey: modelData.key
                selected: IconThemes.selection === modelData.id
                onClicked: IconThemes.selection = modelData.id
            }
        }
    }

    Text {
        width: parent.width
        text: qsTr("Icon themes are folders in %1, each with an index.theme. Icons a theme lacks come from Adwaita.").arg(IconThemes.directory)
        color: Theme.dimFg
        font.pixelSize: Theme.fontSize - 1
        wrapMode: Text.Wrap
    }

    Column {
        width: parent.width
        spacing: 6
        visible: IconThemes.problems.length > 0

        Text {
            text: qsTr("Problems with icon themes")
            color: Theme.destructive
            font.pixelSize: Theme.fontSize
            font.bold: true
        }
        Repeater {
            model: IconThemes.problems
            Text {
                required property string modelData
                width: root.width
                text: modelData
                color: Theme.dimFg
                font.pixelSize: Theme.fontSize - 1
                wrapMode: Text.Wrap
            }
        }
    }
}
