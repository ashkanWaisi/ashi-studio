#include "timeline.h"

#include <QJsonArray>
#include <QUuid>
#include <algorithm>

namespace ashi {

QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

int Timeline::addTrack(const QString& name)
{
    Track t;
    t.id = newId();
    t.name = name.isEmpty() ? QStringLiteral("Track %1").arg(m_tracks.size() + 1) : name;
    m_tracks.append(t);
    return m_tracks.size() - 1;
}

bool Timeline::removeTrack(int trackIndex)
{
    if (!isValidTrack(trackIndex))
        return false;
    m_tracks.removeAt(trackIndex);
    return true;
}

bool Timeline::isValidClip(int trackIndex, int clipIndex) const
{
    return isValidTrack(trackIndex) && clipIndex >= 0 && clipIndex < m_tracks[trackIndex].clips.size();
}

bool Timeline::overlapsAny(int trackIndex, qint64 start, qint64 end, int ignoreClip) const
{
    const auto& clips = m_tracks[trackIndex].clips;
    for (int i = 0; i < clips.size(); ++i) {
        if (i == ignoreClip)
            continue;
        // Half-open intervals: touching at a boundary is allowed.
        if (start < clips[i].endMs() && clips[i].startMs < end)
            return true;
    }
    return false;
}

void Timeline::sortTrack(int trackIndex)
{
    auto& clips = m_tracks[trackIndex].clips;
    std::stable_sort(clips.begin(), clips.end(),
                     [](const Clip& a, const Clip& b) { return a.startMs < b.startMs; });
}

QString Timeline::addClip(int trackIndex, const QString& sourcePath, qint64 sourceDurationMs,
                          bool hasAudio, qint64 startMs)
{
    if (!isValidTrack(trackIndex) || sourceDurationMs <= 0)
        return {};

    if (startMs < 0) {
        startMs = 0;
        for (const Clip& c : m_tracks[trackIndex].clips)
            startMs = std::max(startMs, c.endMs());
    }

    Clip c;
    c.id = newId();
    c.sourcePath = sourcePath;
    c.sourceDurationMs = sourceDurationMs;
    c.inMs = 0;
    c.outMs = sourceDurationMs;
    c.startMs = startMs;
    c.hasAudio = hasAudio;

    if (overlapsAny(trackIndex, c.startMs, c.endMs(), -1))
        return {};

    m_tracks[trackIndex].clips.append(c);
    sortTrack(trackIndex);
    return c.id;
}

bool Timeline::removeClip(int trackIndex, int clipIndex)
{
    if (!isValidClip(trackIndex, clipIndex))
        return false;
    m_tracks[trackIndex].clips.removeAt(clipIndex);
    return true;
}

bool Timeline::moveClip(int trackIndex, int clipIndex, qint64 newStartMs)
{
    if (!isValidClip(trackIndex, clipIndex) || newStartMs < 0)
        return false;
    Clip& c = m_tracks[trackIndex].clips[clipIndex];
    if (overlapsAny(trackIndex, newStartMs, newStartMs + c.durationMs(), clipIndex))
        return false;
    c.startMs = newStartMs;
    sortTrack(trackIndex);
    return true;
}

bool Timeline::trimClip(int trackIndex, int clipIndex, TrimEdge edge, qint64 deltaMs)
{
    if (!isValidClip(trackIndex, clipIndex) || deltaMs == 0)
        return false;

    Clip& c = m_tracks[trackIndex].clips[clipIndex];
    const qint64 minDuration = 1; // at least 1 ms must remain

    if (edge == TrimEdge::In) {
        // Moving the in point right shortens the clip and keeps the timeline
        // position of the remaining media stable: the start moves with it.
        qint64 newIn = c.inMs + deltaMs;
        qint64 newStart = c.startMs + deltaMs;
        if (newIn < 0 || newStart < 0 || newIn >= c.outMs - minDuration)
            return false;
        if (overlapsAny(trackIndex, newStart, newStart + (c.outMs - newIn), clipIndex))
            return false;
        c.inMs = newIn;
        c.startMs = newStart;
    } else {
        qint64 newOut = c.outMs + deltaMs;
        if (newOut > c.sourceDurationMs || newOut <= c.inMs + minDuration)
            return false;
        if (overlapsAny(trackIndex, c.startMs, c.startMs + (newOut - c.inMs), clipIndex))
            return false;
        c.outMs = newOut;
    }
    sortTrack(trackIndex);
    return true;
}

int Timeline::splitClipAt(int trackIndex, int clipIndex, qint64 timelineMs)
{
    if (!isValidClip(trackIndex, clipIndex))
        return -1;
    auto& clips = m_tracks[trackIndex].clips;
    Clip left = clips[clipIndex];
    const qint64 offset = timelineMs - left.startMs;
    if (offset <= 0 || offset >= left.durationMs())
        return -1;

    Clip right = left;
    right.id = newId();
    right.inMs = left.inMs + offset;
    right.startMs = timelineMs;

    left.outMs = left.inMs + offset;

    clips[clipIndex] = left;
    clips.insert(clipIndex + 1, right);
    return clipIndex + 1;
}

bool Timeline::setClipEffect(int trackIndex, int clipIndex, const QString& effectId)
{
    if (!isValidClip(trackIndex, clipIndex))
        return false;
    m_tracks[trackIndex].clips[clipIndex].effectId = effectId;
    return true;
}

int Timeline::clipIndexAt(int trackIndex, qint64 timelineMs) const
{
    if (!isValidTrack(trackIndex))
        return -1;
    const auto& clips = m_tracks[trackIndex].clips;
    for (int i = 0; i < clips.size(); ++i) {
        if (timelineMs >= clips[i].startMs && timelineMs < clips[i].endMs())
            return i;
    }
    return -1;
}

qint64 Timeline::durationMs() const
{
    qint64 end = 0;
    for (const Track& t : m_tracks)
        for (const Clip& c : t.clips)
            end = std::max(end, c.endMs());
    return end;
}

QJsonObject Timeline::toJson() const
{
    QJsonArray tracks;
    for (const Track& t : m_tracks) {
        QJsonArray clips;
        for (const Clip& c : t.clips) {
            QJsonObject co;
            co["id"] = c.id;
            co["sourcePath"] = c.sourcePath;
            co["effectId"] = c.effectId;
            co["sourceDurationMs"] = c.sourceDurationMs;
            co["inMs"] = c.inMs;
            co["outMs"] = c.outMs;
            co["startMs"] = c.startMs;
            co["hasAudio"] = c.hasAudio;
            clips.append(co);
        }
        QJsonObject to;
        to["id"] = t.id;
        to["name"] = t.name;
        to["muted"] = t.muted;
        to["locked"] = t.locked;
        to["clips"] = clips;
        tracks.append(to);
    }
    return QJsonObject{{"tracks", tracks}};
}

Timeline Timeline::fromJson(const QJsonObject& obj, QString* error)
{
    Timeline tl;
    const QJsonArray tracks = obj.value("tracks").toArray();
    for (const QJsonValue& tv : tracks) {
        const QJsonObject to = tv.toObject();
        Track t;
        t.id = to.value("id").toString(newId());
        t.name = to.value("name").toString();
        t.muted = to.value("muted").toBool();
        t.locked = to.value("locked").toBool();
        for (const QJsonValue& cv : to.value("clips").toArray()) {
            const QJsonObject co = cv.toObject();
            Clip c;
            c.id = co.value("id").toString(newId());
            c.sourcePath = co.value("sourcePath").toString();
            c.effectId = co.value("effectId").toString();
            c.sourceDurationMs = co.value("sourceDurationMs").toVariant().toLongLong();
            c.inMs = co.value("inMs").toVariant().toLongLong();
            c.outMs = co.value("outMs").toVariant().toLongLong();
            c.startMs = co.value("startMs").toVariant().toLongLong();
            c.hasAudio = co.value("hasAudio").toBool();
            if (c.sourcePath.isEmpty() || c.outMs <= c.inMs || c.inMs < 0 || c.startMs < 0) {
                if (error) *error = QStringLiteral("Invalid clip in project file");
                return Timeline();
            }
            t.clips.append(c);
        }
        std::stable_sort(t.clips.begin(), t.clips.end(),
                         [](const Clip& a, const Clip& b) { return a.startMs < b.startMs; });
        tl.m_tracks.append(t);
    }
    // Reject files whose clips overlap on a track.
    for (const Track& t : tl.m_tracks)
        for (int i = 1; i < t.clips.size(); ++i)
            if (t.clips[i].startMs < t.clips[i - 1].endMs()) {
                if (error) *error = QStringLiteral("Overlapping clips in project file");
                return Timeline();
            }
    return tl;
}

} // namespace ashi
