import QtQuick
import MacFiles

// Upstream's search filter popover: file types, several at once, and how far
// back one of the dates of a file may lie. Choices apply at once. Fill the
// window content with it and call show() with the card's top right corner.
Item {
    id: root

    property bool open: false
    property point origin

    // Flags and values of core::SearchType, SearchPeriod and SearchDateField.
    readonly property var types: [
        { flag: 1, text: qsTr("Audio"), icon: "audio-x-generic-symbolic" },
        { flag: 2, text: qsTr("Documents"), icon: "rich-text-symbolic" },
        { flag: 4, text: qsTr("Folders"), icon: "folder-symbolic" },
        { flag: 8, text: qsTr("Images"), icon: "image-print-symbolic" },
        { flag: 16, text: qsTr("PDF"), icon: "rich-text-symbolic" },
        { flag: 32, text: qsTr("Spreadsheets"), icon: "x-office-spreadsheet-symbolic" },
        { flag: 64, text: qsTr("Text"), icon: "paper-symbolic" },
        { flag: 128, text: qsTr("Videos"), icon: "camera-video-symbolic" }
    ]
    readonly property var periods: [
        { value: 1, text: qsTr("Today") },
        { value: 2, text: qsTr("Yesterday") },
        { value: 3, text: qsTr("Past Week") },
        { value: 4, text: qsTr("Past Month") },
        { value: 5, text: qsTr("Past Year") }
    ]
    // In upstream's order, which is also the order of core::SearchDateField.
    readonly property var fields: [
        { text: qsTr("Used"), heading: qsTr("Date Used") },
        { text: qsTr("Modified"), heading: qsTr("Date Modified") },
        { text: qsTr("Created"), heading: qsTr("Date Created") }
    ]

    anchors.fill: parent
    z: 100
    visible: open || card.opacity > 0

    function show(x, y) {
        origin = Qt.point(x, y)
        fieldList.open = false
        open = true
        forceActiveFocus()
    }

    function close() {
        open = false
    }

    Keys.onEscapePressed: fieldList.open ? fieldList.open = false : close()

    // A press outside the card closes it and goes no further.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: root.close()
        onWheel: wheel => wheel.accepted = true
    }

    Rectangle {
        id: card
        objectName: "searchFiltersCard"
        x: Math.max(8, Math.min(root.origin.x - width, root.width - width - 8))
        y: root.origin.y
        width: 364
        height: column.height + 24
        radius: Theme.radiusCard
        color: Theme.popoverBg
        border.width: 1
        border.color: Theme.border
        opacity: root.open ? 1 : 0
        scale: root.open ? 1 : 0.96
        transformOrigin: Item.TopRight

        Behavior on opacity { NumberAnimation { duration: Theme.durationHover } }
        Behavior on scale { NumberAnimation { duration: Theme.durationHover; easing.type: Easing.OutCubic } }

        MouseArea { // presses on the card close only the date list
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onPressed: fieldList.open = false
        }

        Column {
            id: column
            x: 12
            y: 12
            width: parent.width - 24
            spacing: 12

            Text {
                text: qsTr("File Types")
                color: Theme.popoverFg
                font.pixelSize: Theme.fontSize
                font.bold: true
            }
            Flow {
                width: parent.width
                spacing: 6

                Repeater {
                    model: root.types

                    FilterChip {
                        required property var modelData
                        objectName: "typeFilter" + modelData.flag
                        text: modelData.text
                        icon: modelData.icon
                        active: (Folder.searchTypes & modelData.flag) !== 0
                        onClicked: Folder.searchTypes = Folder.searchTypes ^ modelData.flag
                    }
                }
            }

            Item {
                width: parent.width
                height: fieldButton.height

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.fields[Folder.searchDateField].heading
                    color: Theme.popoverFg
                    font.pixelSize: Theme.fontSize
                    font.bold: true
                }
                // Upstream's frameless drop-down for the date the period applies to.
                Rectangle {
                    id: fieldButton
                    objectName: "dateFieldButton"
                    anchors.right: parent.right
                    width: fieldRow.implicitWidth + 16
                    height: 28
                    radius: Theme.radiusButton
                    color: "transparent"

                    Accessible.role: Accessible.ComboBox
                    Accessible.name: root.fields[Folder.searchDateField].heading
                    Accessible.onPressAction: fieldList.open = !fieldList.open

                    StateLayer {
                        hovered: fieldHover.hovered
                        pressed: fieldTap.pressed
                    }
                    Row {
                        id: fieldRow
                        anchors.centerIn: parent
                        spacing: 4

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: root.fields[Folder.searchDateField].text
                            color: Theme.popoverFg
                            font.pixelSize: Theme.fontSize
                        }
                        Icon {
                            anchors.verticalCenter: parent.verticalCenter
                            name: "pan-down-symbolic"
                            color: Theme.popoverFg
                        }
                    }
                    HoverHandler { id: fieldHover }
                    TapHandler {
                        id: fieldTap
                        onTapped: fieldList.open = !fieldList.open
                    }
                }
            }
            // The open drop-down lies over these chips, and its MouseArea does
            // not keep their pointer handlers from seeing the press: off while
            // it is open, a press here then only closes it (the card's MouseArea).
            Flow {
                width: parent.width
                spacing: 6
                enabled: !fieldList.open

                Repeater {
                    model: root.periods

                    FilterChip {
                        required property var modelData
                        objectName: "periodFilter" + modelData.value
                        text: modelData.text
                        active: Folder.searchPeriod === modelData.value
                        // Choosing the period that is on turns it off, as upstream.
                        onClicked: Folder.searchPeriod = active ? 0 : modelData.value
                    }
                }
            }
        }

        // The choices of the drop-down, over the card below its button.
        Rectangle {
            id: fieldList
            objectName: "dateFieldList"
            property bool open: false

            visible: open
            x: column.x + column.width - width
            y: column.y + fieldButton.parent.y + fieldButton.height + 4
            z: 1
            width: 160
            height: fieldColumn.height + 12
            radius: Theme.radiusCard
            color: Theme.popoverBg
            border.width: 1
            border.color: Theme.border

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
            }
            Column {
                id: fieldColumn
                x: 6
                y: 6
                width: parent.width - 12

                Repeater {
                    model: root.fields

                    Rectangle {
                        id: choice
                        required property int index

                        function choose() {
                            Folder.searchDateField = index
                            fieldList.open = false
                        }

                        width: fieldColumn.width
                        height: 32
                        radius: Theme.radiusRow
                        color: "transparent"

                        Accessible.role: Accessible.MenuItem
                        Accessible.name: root.fields[index].text
                        Accessible.onPressAction: choose()

                        StateLayer {
                            hovered: choiceHover.hovered
                            pressed: choiceTap.pressed
                        }
                        Text {
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            text: root.fields[choice.index].text
                            color: Theme.popoverFg
                            font.pixelSize: Theme.fontSize
                        }
                        Icon {
                            anchors.right: parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            visible: Folder.searchDateField === choice.index
                            name: "object-select-symbolic"
                            color: Theme.popoverFg
                        }
                        HoverHandler { id: choiceHover }
                        TapHandler {
                            id: choiceTap
                            onTapped: choice.choose()
                        }
                    }
                }
            }
        }
    }
}
