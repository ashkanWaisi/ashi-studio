#include "media_probe.h"

#include "tools.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

namespace ashi {

static double parseRate(const QString& rate)
{
    // ffprobe reports rates as "num/den", e.g. "30000/1001".
    const QStringList parts = rate.split('/');
    if (parts.size() == 2 && parts[1].toDouble() > 0)
        return parts[0].toDouble() / parts[1].toDouble();
    return rate.toDouble();
}

MediaInfo parseProbeJson(const QByteArray& json)
{
    MediaInfo info;
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &err);
    if (doc.isNull() || !doc.isObject()) {
        info.error = QStringLiteral("ffprobe returned unreadable output");
        return info;
    }
    const QJsonObject root = doc.object();

    const QJsonArray streams = root.value("streams").toArray();
    for (const QJsonValue& sv : streams) {
        const QJsonObject s = sv.toObject();
        const QString type = s.value("codec_type").toString();
        if (type == "video" && !info.hasVideo) {
            // Skip attached cover art, which ffprobe reports as a video stream.
            const QJsonObject disp = s.value("disposition").toObject();
            if (disp.value("attached_pic").toInt() == 1)
                continue;
            info.hasVideo = true;
            info.width = s.value("width").toInt();
            info.height = s.value("height").toInt();
            info.fps = parseRate(s.value("avg_frame_rate").toString());
            if (info.fps <= 0)
                info.fps = parseRate(s.value("r_frame_rate").toString());
        } else if (type == "audio") {
            info.hasAudio = true;
        }
    }

    const QJsonObject format = root.value("format").toObject();
    double seconds = format.value("duration").toString().toDouble();
    if (seconds <= 0)
        seconds = format.value("duration").toDouble();
    info.durationMs = static_cast<qint64>(seconds * 1000.0 + 0.5);

    info.ok = info.durationMs > 0 && (info.hasVideo || info.hasAudio);
    if (!info.ok && info.error.isEmpty())
        info.error = QStringLiteral("File has no readable audio or video duration");
    return info;
}

MediaInfo probeMedia(const QString& path)
{
    const QString ffprobe = tools::find(QStringLiteral("ffprobe"));
    if (ffprobe.isEmpty()) {
        MediaInfo info;
        info.error = QStringLiteral("ffprobe was not found. Reinstall ASHI Studio or add FFmpeg to PATH.");
        return info;
    }

    QProcess p;
    p.start(ffprobe, {QStringLiteral("-v"), QStringLiteral("error"),
                      QStringLiteral("-print_format"), QStringLiteral("json"),
                      QStringLiteral("-show_format"), QStringLiteral("-show_streams"),
                      path});
    if (!p.waitForFinished(30000)) {
        p.kill();
        MediaInfo info;
        info.error = QStringLiteral("ffprobe timed out");
        return info;
    }
    if (p.exitCode() != 0) {
        MediaInfo info;
        info.error = QString::fromLocal8Bit(p.readAllStandardError()).trimmed();
        if (info.error.isEmpty())
            info.error = QStringLiteral("ffprobe failed");
        return info;
    }
    return parseProbeJson(p.readAllStandardOutput());
}

} // namespace ashi
