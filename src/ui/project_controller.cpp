#include "project_controller.h"

#include "core/effects.h"
#include "core/media_probe.h"
#include "core/tools.h"

#include <QFileInfo>
#include <QVariantMap>

#include <algorithm>

namespace ashi {

ProjectController::ProjectController(QObject* parent) : QObject(parent)
{
    m_project.timeline.addTrack(QStringLiteral("Video 1"));
    m_project.timeline.addTrack(QStringLiteral("Video 2"));
    connect(&m_exporter, &ExportRunner::progressChanged, this, [this](double f) {
        m_exportProgress = f;
        emit exportStateChanged();
    });
    connect(&m_exporter, &ExportRunner::finished, this, [this](bool ok, const QString& text) {
        m_exportProgress = ok ? 1.0 : 0.0;
        emit exportStateChanged();
        emit message(text, !ok);
    });
}

bool ProjectController::ffmpegAvailable() const
{
    return !tools::find(QStringLiteral("ffmpeg")).isEmpty() &&
           !tools::find(QStringLiteral("ffprobe")).isEmpty();
}

QVariantList ProjectController::tracks() const
{
    QVariantList out;
    const Timeline& tl = m_project.timeline;
    const int selTrack = selectedTrack();
    const int selClip = selectedClip();
    for (int ti = 0; ti < tl.trackCount(); ++ti) {
        const Track& t = tl.tracks()[ti];
        QVariantList clips;
        for (int ci = 0; ci < t.clips.size(); ++ci) {
            const Clip& c = t.clips[ci];
            QVariantMap m;
            m["id"] = c.id;
            m["fileName"] = QFileInfo(c.sourcePath).fileName();
            m["startMs"] = static_cast<int>(c.startMs);
            m["durationMs"] = static_cast<int>(c.durationMs());
            m["inMs"] = static_cast<int>(c.inMs);
            m["outMs"] = static_cast<int>(c.outMs);
            m["sourceDurationMs"] = static_cast<int>(c.sourceDurationMs);
            m["effectId"] = c.effectId;
            m["hasAudio"] = c.hasAudio;
            m["selected"] = (ti == selTrack && ci == selClip);
            clips.append(m);
        }
        QVariantMap tm;
        tm["name"] = t.name;
        tm["muted"] = t.muted;
        tm["clips"] = clips;
        out.append(tm);
    }
    return out;
}

QVariantList ProjectController::effects() const
{
    QVariantList out;
    for (const EffectInfo& e : builtInEffects()) {
        QVariantMap m;
        m["id"] = e.id;
        m["name"] = e.displayName;
        m["category"] = e.category;
        out.append(m);
    }
    return out;
}

void ProjectController::setPlayheadMs(int ms)
{
    const int clamped = qBound(0, ms, std::max(0, durationMs()));
    if (clamped == m_playheadMs)
        return;
    m_playheadMs = clamped;
    emit playheadChanged();
}

QUrl ProjectController::previewSource() const
{
    const int ci = m_project.timeline.clipIndexAt(0, m_playheadMs);
    if (ci < 0)
        return {};
    return QUrl::fromLocalFile(m_project.timeline.tracks()[0].clips[ci].sourcePath);
}

int ProjectController::previewSeekMs() const
{
    const int ci = m_project.timeline.clipIndexAt(0, m_playheadMs);
    if (ci < 0)
        return 0;
    const Clip& c = m_project.timeline.tracks()[0].clips[ci];
    return static_cast<int>(c.inMs + (m_playheadMs - c.startMs));
}

int ProjectController::selectedTrack() const
{
    int t = -1, c = -1;
    return locateClip(m_selectedId, t, c) ? t : -1;
}

int ProjectController::selectedClip() const
{
    int t = -1, c = -1;
    return locateClip(m_selectedId, t, c) ? c : -1;
}

bool ProjectController::locateClip(const QString& id, int& track, int& clip) const
{
    if (id.isEmpty())
        return false;
    const Timeline& tl = m_project.timeline;
    for (int ti = 0; ti < tl.trackCount(); ++ti) {
        const auto& clips = tl.tracks()[ti].clips;
        for (int ci = 0; ci < clips.size(); ++ci) {
            if (clips[ci].id == id) {
                track = ti;
                clip = ci;
                return true;
            }
        }
    }
    return false;
}

void ProjectController::setSelectedId(const QString& id)
{
    m_selectedId = id;
    emit selectionChanged();
    emit changed();
}

void ProjectController::markDirty()
{
    m_dirty = true;
    emit changed();
}

void ProjectController::beginEdit()
{
    m_undo.append(m_project);
    if (m_undo.size() > MaxUndo)
        m_undo.removeFirst();
    m_redo.clear();
}

void ProjectController::dropUndoHistory()
{
    m_undo.clear();
    m_redo.clear();
}

void ProjectController::undo()
{
    if (m_undo.isEmpty())
        return;
    m_redo.append(m_project);
    m_project = m_undo.takeLast();
    m_dirty = true;
    m_playheadMs = std::min(m_playheadMs, durationMs());
    emit playheadChanged();
    emit selectionChanged();
    emit changed();
    emit message(QStringLiteral("Undo"), false);
}

void ProjectController::redo()
{
    if (m_redo.isEmpty())
        return;
    m_undo.append(m_project);
    m_project = m_redo.takeLast();
    m_dirty = true;
    m_playheadMs = std::min(m_playheadMs, durationMs());
    emit playheadChanged();
    emit selectionChanged();
    emit changed();
    emit message(QStringLiteral("Redo"), false);
}

void ProjectController::newProject()
{
    m_project = Project();
    m_project.timeline.addTrack(QStringLiteral("Video 1"));
    m_project.timeline.addTrack(QStringLiteral("Video 2"));
    m_path.clear();
    m_dirty = false;
    m_playheadMs = 0;
    dropUndoHistory();
    setSelectedId(QString());
    emit playheadChanged();
    emit message(QStringLiteral("New project created"), false);
}

bool ProjectController::openProject(const QUrl& file)
{
    Project loaded;
    QString error;
    const QString path = file.toLocalFile();
    if (!loadProject(path, loaded, &error)) {
        emit message(QStringLiteral("Could not open project: %1").arg(error), true);
        return false;
    }
    m_project = loaded;
    m_path = path;
    m_dirty = false;
    m_playheadMs = 0;
    dropUndoHistory();
    setSelectedId(QString());
    emit playheadChanged();
    emit message(QStringLiteral("Opened %1").arg(QFileInfo(path).fileName()), false);
    return true;
}

bool ProjectController::saveProject()
{
    if (m_path.isEmpty())
        return false;
    return saveProjectAs(QUrl::fromLocalFile(m_path));
}

bool ProjectController::saveProjectAs(const QUrl& file)
{
    QString path = file.toLocalFile();
    if (!path.endsWith(QStringLiteral(".ashi"), Qt::CaseInsensitive))
        path += QStringLiteral(".ashi");
    QString error;
    if (!ashi::saveProject(m_project, path, &error)) {
        emit message(QStringLiteral("Save failed: %1").arg(error), true);
        return false;
    }
    m_path = path;
    m_project.settings.name = QFileInfo(path).completeBaseName();
    m_dirty = false;
    emit changed();
    emit message(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()), false);
    return true;
}

bool ProjectController::importMedia(const QUrl& file)
{
    const QString path = file.toLocalFile();
    const MediaInfo info = probeMedia(path);
    if (!info.ok) {
        emit message(QStringLiteral("Cannot import %1: %2").arg(QFileInfo(path).fileName(), info.error), true);
        return false;
    }
    // Import to the selected track, or the first track when nothing is selected.
    const int track = selectedTrack() >= 0 ? selectedTrack() : 0;
    beginEdit();
    const QString id = m_project.timeline.addClip(track, path, info.durationMs, info.hasAudio);
    if (id.isEmpty()) {
        m_undo.removeLast();
        emit message(QStringLiteral("Could not add clip: it overlaps another clip on this track"), true);
        return false;
    }
    markDirty();
    emit message(QStringLiteral("Imported %1").arg(QFileInfo(path).fileName()), false);
    return true;
}

void ProjectController::addTrack()
{
    beginEdit();
    m_project.timeline.addTrack();
    markDirty();
}

void ProjectController::toggleMute(int track)
{
    if (!m_project.timeline.isValidTrack(track))
        return;
    beginEdit();
    auto& t = m_project.timeline.tracks()[track];
    t.muted = !t.muted;
    markDirty();
}

void ProjectController::selectClip(int track, int clip)
{
    if (!m_project.timeline.isValidClip(track, clip))
        return;
    setSelectedId(m_project.timeline.tracks()[track].clips[clip].id);
}

void ProjectController::clearSelection()
{
    setSelectedId(QString());
}

bool ProjectController::moveClip(int track, int clip, int startMs)
{
    beginEdit();
    if (!m_project.timeline.moveClip(track, clip, startMs)) {
        m_undo.removeLast();
        return false;
    }
    // Selection is tracked by clip id, so it survives re-sorting.
    markDirty();
    return true;
}

bool ProjectController::trimClip(int track, int clip, bool inEdge, int deltaMs)
{
    const auto edge = inEdge ? Timeline::TrimEdge::In : Timeline::TrimEdge::Out;
    beginEdit();
    if (!m_project.timeline.trimClip(track, clip, edge, deltaMs)) {
        m_undo.removeLast();
        return false;
    }
    markDirty();
    return true;
}

void ProjectController::splitAtPlayhead()
{
    const int track = selectedTrack();
    const int ci = m_project.timeline.clipIndexAt(track, m_playheadMs);
    if (track < 0 || ci < 0) {
        emit message(QStringLiteral("Select a clip under the playhead to split it"), true);
        return;
    }
    beginEdit();
    if (m_project.timeline.splitClipAt(track, ci, m_playheadMs) < 0) {
        m_undo.removeLast();
        emit message(QStringLiteral("Playhead must be inside the clip to split it"), true);
        return;
    }
    setSelectedId(QString());
    markDirty();
}

void ProjectController::deleteSelectedClip()
{
    int t = -1, c = -1;
    if (!locateClip(m_selectedId, t, c))
        return;
    beginEdit();
    m_project.timeline.removeClip(t, c);
    setSelectedId(QString());
    markDirty();
}

void ProjectController::setSelectedEffect(const QString& effectId)
{
    int t = -1, c = -1;
    if (!locateClip(m_selectedId, t, c))
        return;
    if (m_project.timeline.tracks()[t].clips[c].effectId == effectId)
        return;
    beginEdit();
    m_project.timeline.setClipEffect(t, c, effectId);
    markDirty();
}

bool ProjectController::exportTimeline(const QUrl& file, int width, int height, double fps, int crf)
{
    if (m_exporter.isRunning()) {
        emit message(QStringLiteral("An export is already running"), true);
        return false;
    }
    const QString ffmpeg = tools::find(QStringLiteral("ffmpeg"));
    if (ffmpeg.isEmpty()) {
        emit message(QStringLiteral("FFmpeg was not found. Reinstall ASHI Studio."), true);
        return false;
    }

    ExportSettings s;
    s.width = width;
    s.height = height;
    s.fps = fps;
    s.crf = qBound(12, crf, 35);
    s.outputPath = file.toLocalFile();
    if (!s.outputPath.endsWith(QStringLiteral(".mp4"), Qt::CaseInsensitive))
        s.outputPath += QStringLiteral(".mp4");

    QString error;
    const QStringList args = buildExportArgs(m_project.timeline, s, &error);
    if (args.isEmpty()) {
        emit message(error, true);
        return false;
    }
    m_exportProgress = 0.0;
    if (!m_exporter.start(ffmpeg, args, m_project.timeline.durationMs())) {
        emit message(QStringLiteral("Could not start FFmpeg"), true);
        return false;
    }
    emit exportStateChanged();
    emit message(QStringLiteral("Exporting to %1").arg(QFileInfo(s.outputPath).fileName()), false);
    return true;
}

void ProjectController::cancelExport()
{
    m_exporter.cancel();
}

} // namespace ashi
