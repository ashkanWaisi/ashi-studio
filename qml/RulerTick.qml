import "Theme.js" as Theme
import QtQuick

// One tick on the timeline ruler. Every fifth tick is a labelled second mark.
Item {
    id: tick
    property int tickIndex: 0
    property real pps: 48
    property int rulerHeight: 28
    property bool major: tickIndex % 5 === 0

    width: 1
    height: rulerHeight

    Rectangle {
        width: 1
        height: tick.major ? 14 : 7
        anchors.bottom: parent.bottom
        color: tick.major ? Theme.textDim : "#44FFFFFF"
    }
    Text {
        visible: tick.major
        x: 4
        y: 2
        text: Math.floor(tick.tickIndex / 60) + ":" + (tick.tickIndex % 60 < 10 ? "0" : "") + (tick.tickIndex % 60)
        color: Theme.textDim
        font.pixelSize: 10
        font.family: Theme.mono
    }
}
