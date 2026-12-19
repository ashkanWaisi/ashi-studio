// ASHI Studio - timeline data model (pure C++, no GUI dependency).
#pragma once

#include <QJsonObject>
#include <QString>
#include <QVector>

namespace ashi {

// All times are integer milliseconds on the timeline or inside the source file.
struct Clip {
    QString id;
    QString sourcePath;
    QString effectId;          // empty = no effect (see effects.h)
    qint64 sourceDurationMs = 0;
    qint64 inMs = 0;           // trim in point inside the source (inclusive)
    qint64 outMs = 0;          // trim out point inside the source (exclusive)
    qint64 startMs = 0;        // position on the timeline
    bool hasAudio = false;

    qint64 durationMs() const { return outMs - inMs; }
    qint64 endMs() const { return startMs + durationMs(); }
};

struct Track {
    QString id;
    QString name;
    bool muted = false;
    bool locked = false;
    QVector<Clip> clips;       // always sorted by startMs, never overlapping
};

class Timeline {
public:
    enum class TrimEdge { In, Out };

    // Tracks ----------------------------------------------------------------
    int trackCount() const { return m_tracks.size(); }
    const QVector<Track>& tracks() const { return m_tracks; }
    QVector<Track>& tracks() { return m_tracks; }
    int addTrack(const QString& name = QString());
    bool removeTrack(int trackIndex);

    // Clips -----------------------------------------------------------------
    // Adds a clip covering the whole source. Returns the clip id, or empty
    // on failure (bad track, or the requested position overlaps another clip).
    // A negative startMs means "append after the last clip on the track".
    QString addClip(int trackIndex, const QString& sourcePath, qint64 sourceDurationMs,
                    bool hasAudio, qint64 startMs = -1);

    bool removeClip(int trackIndex, int clipIndex);
    bool moveClip(int trackIndex, int clipIndex, qint64 newStartMs);
    bool trimClip(int trackIndex, int clipIndex, TrimEdge edge, qint64 deltaMs);
    // Splits the clip at a timeline position. Returns the index of the right half.
    int splitClipAt(int trackIndex, int clipIndex, qint64 timelineMs);
    bool setClipEffect(int trackIndex, int clipIndex, const QString& effectId);

    // Lookup ----------------------------------------------------------------
    // Finds the clip on a track covering the timeline position, or -1.
    int clipIndexAt(int trackIndex, qint64 timelineMs) const;
    qint64 durationMs() const;     // end of the last clip on any track

    // Serialization ---------------------------------------------------------
    QJsonObject toJson() const;
    static Timeline fromJson(const QJsonObject& obj, QString* error = nullptr);

    bool isValidTrack(int trackIndex) const { return trackIndex >= 0 && trackIndex < m_tracks.size(); }
    bool isValidClip(int trackIndex, int clipIndex) const;

private:
    bool overlapsAny(int trackIndex, qint64 start, qint64 end, int ignoreClip) const;
    void sortTrack(int trackIndex);

    QVector<Track> m_tracks;
};

QString newId();

} // namespace ashi
