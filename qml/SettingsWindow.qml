import QtQuick
import MacFiles

// Settings: color theme picker, GNOME theme import, problems in theme files, icon theme picker
// and Folder Access (the Full Disk Access guide).
Window {
    id: root

    width: 560
    height: 520
    minimumWidth: 420
    minimumHeight: 360
    title: qsTr("Settings")
    color: Theme.windowBg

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

            GnomeThemeImport {
                width: parent.width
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

            IconThemePicker {
                width: parent.width
            }

            // Full Disk Access: the startup guide, always reachable here.
            Text {
                topPadding: 8
                text: qsTr("Folder Access")
                color: Theme.windowFg
                font.pixelSize: Theme.fontSize + 5
                font.bold: true
            }

            Rectangle {
                objectName: "settingsFolderAccess"
                width: parent.width
                height: accessColumn.height + 28
                radius: Theme.radiusCard
                color: Theme.cardBg
                border.width: 1
                border.color: Theme.border

                Column {
                    id: accessColumn
                    x: 14
                    y: 14
                    width: parent.width - 28
                    spacing: 12

                    FullDiskAccessGuide {
                        id: accessGuide
                        width: parent.width
                    }
                    Row {
                        spacing: 8
                        TextButton {
                            objectName: "settingsOpenPrivacy"
                            visible: !DiskAccess.fullDiskAccess
                            text: qsTr("Open System Settings")
                            kind: "suggested"
                            onClicked: DiskAccess.openSettings()
                        }
                        TextButton {
                            objectName: "settingsCheckAccess"
                            text: qsTr("Check Again")
                            onClicked: {
                                DiskAccess.check()
                                accessGuide.checkedAgain = true
                            }
                        }
                    }
                    CheckButton {
                        objectName: "settingsGuideAtStart"
                        text: qsTr("Show this guide when the app starts without it")
                        checked: DiskAccess.guideAtStart
                        onToggled: DiskAccess.guideAtStart = !DiskAccess.guideAtStart
                    }
                }
            }
        }
    }
}
