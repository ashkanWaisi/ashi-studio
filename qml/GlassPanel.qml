import "Theme.js" as Theme
import QtQuick

// A frosted glass surface: translucent layered fill, a soft top sheen,
// a fine specular edge and a depth shadow. Qt 6.4 has no backdrop blur in
// Quick without MultiEffect, so the frost is simulated with layered gradients.
Item {
    id: root

    property real radius: Theme.radius
    property real sheen: 1.0          // scales the top highlight
    default property alias content: holder.data

    // Depth shadow
    Rectangle {
        anchors.fill: body
        anchors.topMargin: 6
        anchors.leftMargin: 2
        anchors.rightMargin: 2
        radius: root.radius + 2
        color: "#66000000"
        z: -2
    }

    Rectangle {
        id: body
        anchors.fill: parent
        radius: root.radius
        color: Theme.glassBase
        border.width: 1
        border.color: Theme.glassBorder
        clip: true

        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.10 * root.sheen) }
            GradientStop { position: 0.35; color: Qt.rgba(1, 1, 1, 0.03 * root.sheen) }
            GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
        }

        // Specular edge along the top
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: root.radius
            anchors.rightMargin: root.radius
            height: 1
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "#00FFFFFF" }
                GradientStop { position: 0.5; color: Theme.specular }
                GradientStop { position: 1.0; color: "#00FFFFFF" }
            }
        }
    }

    Item {
        id: holder
        anchors.fill: parent
        anchors.margins: 1
    }
}
