// Bridges the pure C++ core (project, timeline, export) to QML.
#pragma once

#include "core/export.h"
#include "core/project.h"

#include <QObject>
#include <QUrl>
#include <QVariantList>

namespace ashi {

class ProjectController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString projectName READ projectName NOTIFY changed)
    Q_PROPERTY(bool dirty READ dirty NOTIFY changed)
    Q_PROPERTY(QString projectPath READ projectPath NOTIFY changed)
    Q_PROPERTY(int width READ width NOTIFY changed)
    Q_PROPERTY(int height READ height NOTIFY changed)
    Q_PROPERTY(double fps READ fps NOTIFY changed)
    Q_PROPERTY(int durationMs READ durationMs NOTIFY changed)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY changed)
    Q_PROPERTY(QVariantList effects READ effects CONSTANT)
    Q_PROPERTY(int playheadMs READ playheadMs WRITE setPlayheadMs NOTIFY playheadChanged)
    Q_PROPERTY(int selectedTrack READ selectedTrack NOTIFY selectionChanged)
    Q_PROPERTY(int selectedClip READ selectedClip NOTIFY selectionChanged)
    Q_PROPERTY(QUrl previewSource READ previewSource NOTIFY playheadChanged)
    Q_PROPERTY(int previewSeekMs READ previewSeekMs NOTIFY playheadChanged)
    Q_PROPERTY(bool exporting READ exporting NOTIFY exportStateChanged)
    Q_PROPERTY(double exportProgress READ exportProgress NOTIFY exportStateChanged)
    Q_PROPERTY(bool ffmpegAvailable READ ffmpegAvailable CONSTANT)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY changed)

public:
    explicit ProjectController(QObject* parent = nullptr);

    QString projectName() const { return m_project.settings.name; }
    bool dirty() const { return m_dirty; }
    QString projectPath() const { return m_path; }
    int width() const { return m_project.settings.width; }
    int height() const { return m_project.settings.height; }
    double fps() const { return m_project.settings.fps; }
    int durationMs() const { return static_cast<int>(m_project.timeline.durationMs()); }
    QVariantList tracks() const;
    QVariantList effects() const;
    int playheadMs() const { return m_playheadMs; }
    void setPlayheadMs(int ms);
    int selectedTrack() const;
    int selectedClip() const;
    QUrl previewSource() const;
    int previewSeekMs() const;
    bool exporting() const { return m_exporter.isRunning(); }
    double exportProgress() const { return m_exportProgress; }
    bool ffmpegAvailable() const;
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }

    Q_INVOKABLE void newProject();
    Q_INVOKABLE bool openProject(const QUrl& file);
    Q_INVOKABLE bool saveProject();
    Q_INVOKABLE bool saveProjectAs(const QUrl& file);
    Q_INVOKABLE bool importMedia(const QUrl& file);
    Q_INVOKABLE void addTrack();
    Q_INVOKABLE void toggleMute(int track);
    Q_INVOKABLE void selectClip(int track, int clip);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE bool moveClip(int track, int clip, int startMs);
    Q_INVOKABLE bool trimClip(int track, int clip, bool inEdge, int deltaMs);
    Q_INVOKABLE void splitAtPlayhead();
    Q_INVOKABLE void deleteSelectedClip();
    Q_INVOKABLE void setSelectedEffect(const QString& effectId);
    Q_INVOKABLE bool exportTimeline(const QUrl& file, int width, int height, double fps, int crf);
    Q_INVOKABLE void cancelExport();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

signals:
    void changed();
    void playheadChanged();
    void selectionChanged();
    void exportStateChanged();
    void message(const QString& text, bool isError);

private:
    void markDirty();
    // Call before any edit: stores the current state so it can be restored.
    void beginEdit();
    void dropUndoHistory();
    void setSelectedId(const QString& id);
    bool locateClip(const QString& id, int& track, int& clip) const;

    Project m_project;
    QVector<Project> m_undo;
    QVector<Project> m_redo;
    static constexpr int MaxUndo = 100;
    QString m_path;
    bool m_dirty = false;
    int m_playheadMs = 0;
    QString m_selectedId;
    double m_exportProgress = 0.0;
    ExportRunner m_exporter;
};

} // namespace ashi
