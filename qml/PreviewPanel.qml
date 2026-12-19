import "Theme.js" as Theme
import QtQuick
import QtQuick.Layouts
import QtMultimedia

// Preview monitor. Plays the track-1 clip under the playhead using Qt
// Multimedia's FFmpeg-backed pipeline and advances the playhead while playing.
GlassPanel {
    id: root

    function togglePlay() {
        playing = !playing
    }

    property bool playing: false

    function formatTime(ms) {
        var t = Math.max(0, Math.floor(ms))
        var m = Math.floor(t / 60000)
        var s = Math.floor((t % 60000) / 1000)
        var f = Math.floor((t % 1000) / 33.3)
        return (m < 10 ? "0" : "") + m + ":" + (s < 10 ? "0" : "") + s + ":" + (f < 10 ? "0" : "") + f
    }

    onPlayingChanged: {
        if (playing) {
            if (project.playheadMs >= project.durationMs) project.playheadMs = 0
            if (player.source.toString() === "") player.source = project.previewSource
            player.position = project.previewSeekMs
            player.play()
            ticker.start()
        } else {
            player.pause()
            ticker.stop()
        }
    }

    // Follow the playhead when it moves to a different clip.
    Connections {
        target: project
        function onPlayheadChanged() {
            var src = project.previewSource
            if (player.source.toString() !== src.toString()) {
                player.source = src
            }
            if (!root.playing) {
                player.position = project.previewSeekMs
            }
        }
    }

    MediaPlayer {
        id: player
        audioOutput: AudioOutput { id: audio; volume: 1.0 }
        videoOutput: video
        onPlaybackStateChanged: {
            if (playbackState === MediaPlayer.StoppedState && root.playing && position > 0 &&
                    project.previewSource.toString() === "") {
                root.playing = false
            }
        }
    }

    Timer {
        id: ticker
        interval: 33
        repeat: true
        onTriggered: {
            var next = project.playheadMs + 33
            if (next >= project.durationMs) {
                project.playheadMs = project.durationMs
                root.playing = false
                return
            }
            project.playheadMs = next
            // Re-sync the decoder only when it drifts, to avoid stutter.
            if (Math.abs(player.position - project.previewSeekMs) > 250 && project.previewSource.toString() !== "") {
                player.position = project.previewSeekMs
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "Preview"
                color: Theme.text
                font.pixelSize: Theme.fontTitle
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            Text {
                text: root.formatTime(project.playheadMs) + "  /  " + root.formatTime(project.durationMs)
                color: Theme.accent
                font.family: Theme.mono
                font.pixelSize: Theme.fontBody
            }
        }

        // Frame: 16:9 letterboxed area on a dark glass well
        Rectangle {
            id: well
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: "#000000"
            border.width: 1
            border.color: "#1AFFFFFF"
            clip: true

            VideoOutput {
                id: video
                anchors.fill: parent
                fillMode: VideoOutput.PreserveAspectFit
            }
            Text {
                anchors.centerIn: parent
                visible: project.previewSource.toString() === ""
                text: project.durationMs === 0 ? "Import media to begin" : "No clip at playhead"
                color: Theme.textDim
                font.pixelSize: Theme.fontBody
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            GlassButton {
                text: root.playing ? "Pause" : "Play"
                accent: true
                onClicked: root.togglePlay()
            }
            GlassButton { text: "Start"; onClicked: { root.playing = false; project.playheadMs = 0 } }
            GlassButton { text: "−1f"; onClicked: project.playheadMs = project.playheadMs - 33 }
            GlassButton { text: "+1f"; onClicked: project.playheadMs = project.playheadMs + 33 }
            Item { Layout.fillWidth: true }
        }
    }
}
