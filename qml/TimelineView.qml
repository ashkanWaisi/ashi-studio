import "Theme.js" as Theme
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Multitrack timeline: ruler with playhead, track headers, lanes of clips.
GlassPanel {
    id: root

    property real pps: 48                // pixels per second
    readonly property int laneHeight: 64
    readonly property int headerWidth: 132
    readonly property int rulerHeight: 28

    function msToPx(ms) { return ms / 1000 * pps }
    function setPlayheadFromPx(px) { project.playheadMs = Math.round(px / pps * 1000) }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Text {
                text: "Timeline"
                color: Theme.text
                font.pixelSize: Theme.fontTitle
                font.bold: true
            }
            Text {
                text: "Click a clip to select · drag to move · drag edges to trim · S to split"
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Text { text: "Zoom"; color: Theme.textDim; font.pixelSize: Theme.fontSmall }
            Slider {
                id: zoom
                from: 12
                to: 160
                value: root.pps
                implicitWidth: 150
                onMoved: root.pps = value
            }
            GlassButton { text: "Add track"; onClicked: project.addTrack() }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // ---- Track headers ----------------------------------------
            Column {
                Layout.preferredWidth: root.headerWidth
                Layout.fillHeight: true
                Item { width: parent.width; height: root.rulerHeight }
                Repeater {
                    model: project.tracks
                    delegate: Item {
                        required property var modelData
                        width: root.headerWidth - 8
                        height: root.laneHeight
                        Rectangle {
                            anchors.fill: parent
                            anchors.topMargin: 4
                            anchors.bottomMargin: 4
                            radius: 10
                            color: Qt.rgba(1, 1, 1, 0.04)
                            border.width: 1
                            border.color: "#1AFFFFFF"
                        }
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 12
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.name
                            color: modelData.muted ? Theme.textDim : Theme.text
                            font.pixelSize: Theme.fontBody
                        }
                        GlassButton {
                            anchors.right: parent.right
                            anchors.rightMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            implicitWidth: 34
                            implicitHeight: 26
                            text: modelData.muted ? "Unmute" : "Mute"
                            active: modelData.muted
                            onClicked: project.toggleMute(index)
                        }
                    }
                }
            }

            // ---- Scrollable ruler + lanes -----------------------------
            Flickable {
                id: scroller
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: Math.max(width, root.msToPx(project.durationMs + 20000))
                contentHeight: root.rulerHeight + lanes.height

                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

                Item {
                    width: scroller.contentWidth
                    height: scroller.contentHeight

                    // Ruler
                    Item {
                        id: ruler
                        width: parent.width
                        height: root.rulerHeight

                        Repeater {
                            model: Math.ceil(scroller.contentWidth / root.pps) + 1
                            delegate: RulerTick {
                                required property int index
                                tickIndex: index
                                pps: root.pps
                                rulerHeight: root.rulerHeight
                                x: index * root.pps
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onPressed: (mouse) => root.setPlayheadFromPx(mouse.x)
                            onPositionChanged: (mouse) => { if (pressed) root.setPlayheadFromPx(mouse.x) }
                        }
                    }

                    // Lanes
                    Column {
                        id: lanes
                        y: root.rulerHeight
                        width: parent.width
                        Repeater {
                            model: project.tracks
                            delegate: Item {
                                id: lane
                                required property var modelData
                                required property int index
                                readonly property int trackIndex: index
                                width: lanes.width
                                height: root.laneHeight

                                Rectangle {
                                    anchors.fill: parent
                                    anchors.topMargin: 4
                                    anchors.bottomMargin: 4
                                    radius: 10
                                    color: Theme.trackLane
                                    border.width: 1
                                    border.color: "#12FFFFFF"
                                    opacity: lane.modelData.muted ? 0.5 : 1.0
                                }
                                // Click on empty lane space clears the selection.
                                TapHandler {
                                    onTapped: project.clearSelection()
                                }

                                Repeater {
                                    model: lane.modelData.clips
                                    delegate: ClipBlock {
                                        required property var modelData
                                        required property int index
                                        pps: root.pps
                                        trackIndex: lane.trackIndex
                                        clipIndex: index
                                        startMs: modelData.startMs
                                        durationMs: modelData.durationMs
                                        inMs: modelData.inMs
                                        outMs: modelData.outMs
                                        sourceDurationMs: modelData.sourceDurationMs
                                        fileName: modelData.fileName
                                        selected: modelData.selected
                                        onSelectRequested: project.selectClip(trackIndex, clipIndex)
                                        onMoveCommitted: (ms) => project.moveClip(trackIndex, clipIndex, ms)
                                        onTrimCommitted: (inEdge, delta) => project.trimClip(trackIndex, clipIndex, inEdge, delta)
                                    }
                                }
                            }
                        }
                    }

                    // Playhead
                    Rectangle {
                        x: root.msToPx(project.playheadMs)
                        y: 0
                        width: 2
                        height: parent.height
                        color: Theme.accent
                        z: 10
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 0
                            width: 10
                            height: 10
                            radius: 5
                            color: Theme.accent
                        }
                    }
                }
            }
        }
    }
}
