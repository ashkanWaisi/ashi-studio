import "Theme.js" as Theme
import QtQuick
import QtQuick.Layouts

// Effects library. Clicking an effect applies it to the selected clip.
GlassPanel {
    id: root

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: "Effects"
            color: Theme.text
            font.pixelSize: Theme.fontTitle
            font.bold: true
        }
        Text {
            Layout.fillWidth: true
            text: project.selectedClip >= 0 ? "Click to apply to the selected clip" : "Select a clip to apply an effect"
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: project.effects
            boundsBehavior: Flickable.StopAtBounds

            delegate: Item {
                required property var modelData
                width: list.width
                height: 46

                readonly property bool applied: project.selectedClip >= 0 &&
                    project.tracks.length > project.selectedTrack &&
                    selectedEffectId === modelData.id
                readonly property string selectedEffectId: {
                    if (project.selectedClip < 0) return ""
                    var clips = project.tracks[project.selectedTrack].clips
                    for (var i = 0; i < clips.length; ++i)
                        if (clips[i].selected) return clips[i].effectId
                    return ""
                }

                Rectangle {
                    anchors.fill: parent
                    radius: 10
                    color: applied ? Qt.rgba(0.36, 0.72, 1, 0.20)
                                   : (ma.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(1, 1, 1, 0.03))
                    border.width: 1
                    border.color: applied ? Qt.rgba(0.36, 0.72, 1, 0.5) : "#1AFFFFFF"
                }
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 0
                    Text {
                        text: modelData.name
                        color: Theme.text
                        font.pixelSize: Theme.fontBody
                    }
                    Text {
                        text: modelData.category
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                }
                MouseArea {
                    id: ma
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: project.setSelectedEffect(modelData.id)
                }
            }
        }
    }
}
