import QtQuick

// The picture of a file: its type icon, replaced by a thumbnail once one has
// loaded. `thumbnail` is the model's thumbnail id, empty for files without one.
Item {
    id: root

    property string iconName
    property string thumbnail
    property real size: 32

    implicitWidth: size
    implicitHeight: size

    Icon {
        anchors.fill: parent
        name: root.iconName
        symbolic: false
        size: root.size
        visible: picture.status !== Image.Ready
    }

    Image {
        id: picture
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        // The path may hold characters that mean something in a URL.
        source: root.thumbnail ? "image://thumbnail/" + encodeURIComponent(root.thumbnail) : ""
        sourceSize: Qt.size(root.size * Screen.devicePixelRatio, root.size * Screen.devicePixelRatio)
    }
}
