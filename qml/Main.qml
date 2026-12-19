import "Theme.js" as Theme
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

ApplicationWindow {
    id: window
    width: 1440
    height: 900
    minimumWidth: 1100
    minimumHeight: 720
    visible: true
    title: (project.dirty ? "• " : "") + project.projectName + " — ASHI Studio"
    color: Theme.canvasBottom

    // Ambient background glow behind the glass panels.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.canvasTop }
            GradientStop { position: 1.0; color: Theme.canvasBottom }
        }
    }
    Glow {
        x: -260; y: -220; width: 1000; height: 900
        glowColor: Theme.accent
        strength: 1.3
    }
    Glow {
        x: window.width - 620; y: window.height - 520; width: 1000; height: 900
        glowColor: Theme.accentDeep
    }

    // ---- Dialogs ---------------------------------------------------------
    FileDialog {
        id: openDialog
        title: "Open project"
        fileMode: FileDialog.OpenFile
        nameFilters: ["ASHI projects (*.ashi)"]
        onAccepted: project.openProject(selectedFile)
    }
    FileDialog {
        id: saveDialog
        title: "Save project"
        fileMode: FileDialog.SaveFile
        nameFilters: ["ASHI projects (*.ashi)"]
        defaultSuffix: "ashi"
        onAccepted: project.saveProjectAs(selectedFile)
    }
    FileDialog {
        id: importDialog
        title: "Import media"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Video and audio (*.mp4 *.mov *.mkv *.webm *.avi *.wav *.mp3 *.m4a)"]
        onAccepted: project.importMedia(selectedFile)
    }
    FileDialog {
        id: exportDialog
        title: "Export timeline"
        fileMode: FileDialog.SaveFile
        nameFilters: ["MP4 video (*.mp4)"]
        defaultSuffix: "mp4"
        onAccepted: project.exportTimeline(selectedFile, project.width, project.height, project.fps, 20)
    }

    // ---- Shortcuts -------------------------------------------------------
    Shortcut { sequence: StandardKey.Save; onActivated: project.projectPath ? project.saveProject() : saveDialog.open() }
    Shortcut { sequence: StandardKey.Open; onActivated: openDialog.open() }
    Shortcut { sequence: "Ctrl+I"; onActivated: importDialog.open() }
    Shortcut { sequence: "Space"; onActivated: preview.togglePlay() }
    Shortcut { sequence: "S"; onActivated: project.splitAtPlayhead() }
    Shortcut { sequences: ["Delete", "Backspace"]; onActivated: project.deleteSelectedClip() }
    Shortcut { sequence: StandardKey.Undo; onActivated: project.undo() }
    Shortcut { sequences: [StandardKey.Redo, "Ctrl+Y"]; onActivated: project.redo() }
    Shortcut { sequence: "Left"; onActivated: project.playheadMs = project.playheadMs - 33 }
    Shortcut { sequence: "Right"; onActivated: project.playheadMs = project.playheadMs + 33 }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.gap
        spacing: Theme.gap

        // ---- Top bar -----------------------------------------------------
        GlassPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 8

                Text {
                    text: "ASHI"
                    color: Theme.accent
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                    font.letterSpacing: 2
                }
                Text {
                    text: "Studio"
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle
                    Layout.rightMargin: 12
                }
                GlassButton { text: "New"; onClicked: project.newProject() }
                GlassButton { text: "Open"; onClicked: openDialog.open() }
                GlassButton { text: "Save"; onClicked: project.projectPath ? project.saveProject() : saveDialog.open() }
                GlassButton { text: "Import"; onClicked: importDialog.open() }
                GlassButton { text: "Split"; onClicked: project.splitAtPlayhead() }
                GlassButton { text: "Delete"; onClicked: project.deleteSelectedClip() }
                GlassButton { text: "Undo"; enabled: project.canUndo; onClicked: project.undo() }
                GlassButton { text: "Redo"; enabled: project.canRedo; onClicked: project.redo() }
                Item { Layout.fillWidth: true }
                Text {
                    text: project.ffmpegAvailable ? "" : "FFmpeg missing"
                    color: Theme.danger
                    font.pixelSize: Theme.fontSmall
                }
                GlassButton {
                    text: project.exporting ? "Exporting " + Math.round(project.exportProgress * 100) + "%" : "Export"
                    accent: true
                    enabled: !project.exporting && project.ffmpegAvailable
                    onClicked: exportDialog.open()
                }
            }
        }

        // ---- Middle row: effects | preview | inspector -------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.gap

            EffectsPanel {
                Layout.preferredWidth: 230
                Layout.fillHeight: true
            }

            PreviewPanel {
                id: preview
                Layout.fillWidth: true
                Layout.fillHeight: true
            }

            InspectorPanel {
                Layout.preferredWidth: 260
                Layout.fillHeight: true
            }
        }

        // ---- Timeline ----------------------------------------------------
        TimelineView {
            Layout.fillWidth: true
            Layout.preferredHeight: 290
        }

        // ---- Status line -------------------------------------------------
        Text {
            id: status
            Layout.fillWidth: true
            color: statusError ? Theme.danger : Theme.textDim
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
            property bool statusError: false
            text: ""
            Connections {
                target: project
                function onMessage(text, isError) {
                    status.text = text
                    status.statusError = isError
                }
            }
        }
    }
}
