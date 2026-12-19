import "Theme.js" as Theme
import QtQuick

// Compact glass button with hover and press response.
Item {
    id: root
    property string text: ""
    property bool accent: false
    property bool active: false
    signal clicked()

    implicitWidth: Math.max(64, label.implicitWidth + 24)
    implicitHeight: 32
    opacity: enabled ? 1.0 : 0.4

    Rectangle {
        id: face
        anchors.fill: parent
        radius: 10
        border.width: 1
        border.color: root.accent ? Qt.rgba(0.36, 0.72, 1, 0.55) : Theme.glassBorder
        color: root.accent
            ? (mouse.pressed ? Theme.accentDeep : Qt.rgba(0.18, 0.50, 0.85, mouse.containsMouse ? 0.55 : 0.42))
            : (root.active ? Qt.rgba(0.36, 0.72, 1, 0.22)
                           : Qt.rgba(1, 1, 1, mouse.pressed ? 0.14 : (mouse.containsMouse ? 0.09 : 0.05)))
        Behavior on color { ColorAnimation { duration: 140 } }
        Behavior on scale { NumberAnimation { duration: 90 } }
        scale: mouse.pressed ? 0.97 : 1.0

        Rectangle {
            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
            anchors.margins: 1
            height: parent.height / 2
            radius: 9
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.12) }
                GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
            }
        }
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        color: root.accent ? "#FFFFFF" : Theme.text
        font.pixelSize: Theme.fontBody
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
