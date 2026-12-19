// Reads duration, dimensions, frame rate and audio presence via ffprobe.
#pragma once

#include <QString>

namespace ashi {

struct MediaInfo {
    bool ok = false;
    QString error;
    qint64 durationMs = 0;
    int width = 0;
    int height = 0;
    double fps = 0.0;
    bool hasVideo = false;
    bool hasAudio = false;
};

// Parses ffprobe JSON output. Exposed separately so it can be unit tested.
MediaInfo parseProbeJson(const QByteArray& json);

// Runs ffprobe synchronously. Intended for user-initiated imports, which are short.
MediaInfo probeMedia(const QString& path);

} // namespace ashi
