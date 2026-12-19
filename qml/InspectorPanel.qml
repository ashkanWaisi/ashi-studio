import "Theme.js" as Theme
import QtQuick
import QtQuick.Layouts

// Shows the selected clip's properties and the project's settings.
GlassPanel {
    id: root

    readonly property var clip: {
        if (project.selectedClip < 0 || project.selectedTrack < 0) return null
        var clips = project.tracks[project.selectedTrack].clips
        return clips[project.selectedClip]
    }

    function effectName(id) {
        if (!id) return "None"
        for (var i = 0; i < project.effects.length; ++i)
            if (project.effects[i].id === id) return project.effects[i].name
        return id
    }

    function fmt(ms) {
        var t = Math.max(0, Math.round(ms))
        var s = (t / 1000).toFixed(2)
        return s + " s"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: "Inspector"
            color: Theme.text
            font.pixelSize: Theme.fontTitle
            font.bold: true
        }

        Text {
            visible: root.clip === null
            Layout.fillWidth: true
            text: "Select a clip on the timeline to see its properties."
            color: Theme.textDim
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            visible: root.clip !== null
            Layout.fillWidth: true
            spacing: 6

            Text {
                Layout.fillWidth: true
                text: root.clip ? root.clip.fileName : ""
                color: Theme.accent
                font.pixelSize: Theme.fontBody
                elide: Text.ElideMiddle
            }
            Repeater {
                model: root.clip ? [
                    ["Start", root.fmt(root.clip.startMs)],
                    ["Duration", root.fmt(root.clip.durationMs)],
                    ["Source in", root.fmt(root.clip.inMs)],
                    ["Source out", root.fmt(root.clip.outMs)],
                    ["Source length", root.fmt(root.clip.sourceDurationMs)],
                    ["Audio", root.clip.hasAudio ? "Yes" : "No"]
                ] : []
                delegate: RowLayout {
                    Layout.fillWidth: true
                    Text { text: modelData[0]; color: Theme.textDim; font.pixelSize: Theme.fontSmall; Layout.fillWidth: true }
                    Text { text: modelData[1]; color: Theme.text; font.family: Theme.mono; font.pixelSize: Theme.fontSmall }
                }
            }
            Text {
                Layout.topMargin: 6
                text: "Effect: " + (root.clip ? root.effectName(root.clip.effectId) : "")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: "#1AFFFFFF" }

        Text {
            text: "Project"
            color: Theme.text
            font.pixelSize: Theme.fontBody
            font.bold: true
        }
        Text {
            Layout.fillWidth: true
            text: project.width + " × " + project.height + " @ " + project.fps.toFixed(2) + " fps"
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        Text {
            Layout.fillWidth: true
            text: "Tracks: " + project.tracks.length
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        Item { Layout.fillHeight: true }
    }
}
