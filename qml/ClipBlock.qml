import "Theme.js" as Theme
import QtQuick

// One clip on a track lane. Move and trim are previewed with local offsets
// while the pointer is down and committed to the model on release, because
// committing mid-drag would rebuild the delegate that is being dragged.
Rectangle {
    id: block

    property real pps: 48
    property int trackIndex: 0
    property int clipIndex: 0
    property int startMs: 0
    property int durationMs: 0
    property int inMs: 0
    property int outMs: 0
    property int sourceDurationMs: 0
    property string fileName: ""
    property bool selected: false

    signal selectRequested()
    signal moveCommitted(int newStartMs)
    signal trimCommitted(bool inEdge, int deltaMs)

    property real moveDx: 0
    property real trimInDx: 0
    property real trimOutDx: 0

    readonly property real minWidth: 8
    readonly property bool dragging: moveHandler.active || inHandler.active || outHandler.active

    function pxToMs(px) { return px / pps * 1000 }

    x: startMs / 1000 * pps + moveDx + trimInDx
    y: 4
    width: Math.max(minWidth, durationMs / 1000 * pps - trimInDx + trimOutDx)
    height: parent.height - 8
    radius: 8
    z: dragging ? 3 : 1
    color: selected ? Theme.clipSelected : Theme.clip
    border.width: 1
    border.color: selected ? "#FFFFFFFF" : Theme.clipBorder
    opacity: dragging ? 0.85 : 1.0
    clip: true

    Rectangle {
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        height: parent.height / 2
        radius: 8
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.14) }
            GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
        }
    }

    Text {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.topMargin: 6
        text: block.fileName
        color: Theme.text
        font.pixelSize: Theme.fontSmall
        elide: Text.ElideMiddle
    }

    Text {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 10
        anchors.bottomMargin: 5
        text: (block.durationMs / 1000).toFixed(2) + " s"
        color: Theme.textDim
        font.family: Theme.mono
        font.pixelSize: 10
        visible: block.width > 70
    }

    TapHandler {
        onTapped: block.selectRequested()
    }

    DragHandler {
        id: moveHandler
        target: null
        yAxis.enabled: false
        onActiveTranslationChanged: block.moveDx = activeTranslation.x
        onActiveChanged: {
            if (!active) {
                const raw = block.startMs / 1000 * block.pps + block.moveDx
                const snapped = Math.max(0, Math.round(block.pxToMs(raw) / 100) * 100)
                block.moveDx = 0
                if (snapped !== block.startMs)
                    block.moveCommitted(snapped)
            }
        }
    }

    // Left edge: trims the in point (the clip's start moves with it).
    Item {
        id: inHandle
        width: 8
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        Rectangle { anchors.centerIn: parent; width: 2; height: parent.height * 0.5; radius: 1; color: "#88FFFFFF" }
        DragHandler {
            id: inHandler
            target: null
            yAxis.enabled: false
            // Keep the in point inside the source media.
            xAxis.minimum: -block.msToPxSafe(block.inMs)
            onActiveTranslationChanged: block.trimInDx = activeTranslation.x
            onActiveChanged: {
                if (!active) {
                    const delta = Math.round(block.pxToMs(block.trimInDx))
                    block.trimInDx = 0
                    if (delta !== 0) block.trimCommitted(true, delta)
                }
            }
        }
        HoverHandler { cursorShape: Qt.SizeHorCursor }
    }

    // Right edge: trims the out point.
    Item {
        id: outHandle
        width: 8
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        Rectangle { anchors.centerIn: parent; width: 2; height: parent.height * 0.5; radius: 1; color: "#88FFFFFF" }
        DragHandler {
            id: outHandler
            target: null
            yAxis.enabled: false
            xAxis.maximum: block.msToPxSafe(block.sourceDurationMs - block.outMs)
            onActiveTranslationChanged: block.trimOutDx = activeTranslation.x
            onActiveChanged: {
                if (!active) {
                    const delta = Math.round(block.pxToMs(block.trimOutDx))
                    block.trimOutDx = 0
                    if (delta !== 0) block.trimCommitted(false, delta)
                }
            }
        }
        HoverHandler { cursorShape: Qt.SizeHorCursor }
    }

    function msToPxSafe(ms) { return ms / 1000 * pps }
}
