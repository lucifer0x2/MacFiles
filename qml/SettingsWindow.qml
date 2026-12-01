import QtQuick
import Nautilus
import Nautilus.Native

// Settings: theme picker, the user theme folder and problems found in it.
Window {
    id: root

    width: 560
    height: 520
    minimumWidth: 420
    minimumHeight: 360
    title: qsTr("Settings")
    color: Theme.windowBg

    component TextButton: Rectangle {
        id: button
        property string text
        signal clicked()
        implicitWidth: label.implicitWidth + 28
        implicitHeight: 34
        radius: Theme.radiusButton
        color: buttonTap.pressed ? Theme.activeBg : buttonHover.hovered ? Theme.selectedBg : Theme.hoverBg
        Accessible.role: Accessible.Button
        Accessible.name: text
        Accessible.onPressAction: button.clicked()
        Behavior on color { ColorAnimation { duration: Theme.durationHover } }
        Text {
            id: label
            anchors.centerIn: parent
            text: button.text
            color: Theme.windowFg
            font.pixelSize: Theme.fontSize
            font.bold: true
        }
        HoverHandler { id: buttonHover }
        TapHandler {
            id: buttonTap
            onTapped: button.clicked()
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: column.height + 48
        clip: true

        Column {
            id: column
            x: 24
            y: 24
            width: parent.width - 48
            spacing: 16

            Text {
                text: qsTr("Theme")
                color: Theme.windowFg
                font.pixelSize: Theme.fontSize + 5
                font.bold: true
            }

            Flow {
                width: parent.width
                spacing: 16

                ThemeCard {
                    name: qsTr("Automatic")
                    caption: qsTr("Follows macOS")
                    selected: ThemeManager.selection === ""
                    onClicked: ThemeManager.selection = ""
                }

                Repeater {
                    model: ThemeManager.themes
                    ThemeCard {
                        required property var modelData
                        name: modelData.name
                        caption: modelData.overridesBuiltin ? qsTr("Custom, replaces built-in")
                               : modelData.user ? qsTr("Custom") : qsTr("Built-in")
                        preview: modelData.preview
                        selected: ThemeManager.selection === modelData.name
                        onClicked: ThemeManager.selection = modelData.name
                    }
                }
            }

            // Hidden for now, kept on purpose: the themes-folder hint and its
            // buttons. Reload stays reachable from View > Reload Themes.
            Rectangle {
                visible: false
                width: parent.width
                height: folderColumn.height + 28
                radius: Theme.radiusCard
                color: Theme.cardBg
                border.width: 1
                border.color: Theme.border

                Column {
                    id: folderColumn
                    x: 14
                    y: 14
                    width: parent.width - 28
                    spacing: 10

                    Text {
                        width: parent.width
                        text: qsTr("Custom themes are JSON files in %1. They are loaded each time the app opens. A custom theme with the name of a built-in theme replaces it.").arg(ThemeManager.userDirectory)
                        color: Theme.windowFg
                        font.pixelSize: Theme.fontSize
                        wrapMode: Text.Wrap
                    }
                    Row {
                        spacing: 8
                        TextButton {
                            text: qsTr("Open Themes Folder")
                            onClicked: ThemeManager.revealUserDirectory()
                        }
                        TextButton {
                            text: qsTr("Reload")
                            onClicked: ThemeManager.reload()
                        }
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 6
                visible: ThemeManager.problems.length > 0

                Text {
                    text: qsTr("Problems in theme files")
                    color: Theme.destructive
                    font.pixelSize: Theme.fontSize
                    font.bold: true
                }
                Repeater {
                    model: ThemeManager.problems
                    Text {
                        required property string modelData
                        width: column.width
                        text: modelData
                        color: Theme.dimFg
                        font.pixelSize: Theme.fontSize - 1
                        wrapMode: Text.Wrap
                    }
                }
            }
        }
    }
}
