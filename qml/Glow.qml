import QtQuick

// Soft ambient light for the background. Built from concentric translucent
// circles, so it works on Qt 6.4 where QtQuick has no RadialGradient type.
Item {
    id: root
    property color glowColor: "#5CB8FF"
    property real strength: 1.0

    Repeater {
        model: 8
        delegate: Rectangle {
            required property int index
            readonly property real t: index / 7
            width: root.width * (1 - t * 0.85)
            height: width
            radius: width / 2
            x: (root.width - width) / 2
            y: (root.height - height) / 2
            color: Qt.rgba(root.glowColor.r, root.glowColor.g, root.glowColor.b,
                           root.strength * 0.035 * (1 - t) + 0.004)
        }
    }
}
