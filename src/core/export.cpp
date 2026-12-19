#include "export.h"

#include "effects.h"

#include <QFileInfo>

namespace ashi {

namespace {
QString seconds(qint64 ms)
{
    return QString::number(ms / 1000.0, 'f', 3);
}
} // namespace

QStringList buildExportArgs(const Timeline& timeline, const ExportSettings& s, QString* error)
{
    // Tracks that contain at least one clip, in stacking order (first = bottom).
    QVector<int> used;
    for (int ti = 0; ti < timeline.trackCount(); ++ti)
        if (!timeline.tracks()[ti].clips.isEmpty())
            used.append(ti);
    if (used.isEmpty()) {
        if (error) *error = QStringLiteral("The timeline has no clips to export");
        return {};
    }
    if (s.width < 16 || s.height < 16 || s.width > 8192 || s.height > 8192 || s.fps <= 0) {
        if (error) *error = QStringLiteral("Invalid export resolution or frame rate");
        return {};
    }

    const qint64 total = timeline.durationMs();
    const QString size = QStringLiteral("%1x%2").arg(s.width).arg(s.height);
    const QString fps = QString::number(s.fps, 'f', 3);
    // Scale and pad with a transparent border, so higher tracks do not cover
    // the layers below with black letterbox bars. Alpha is added before padding.
    const QString fit = QStringLiteral(
        "scale=%1:%2:force_original_aspect_ratio=decrease,format=yuva420p,"
        "pad=%1:%2:(ow-iw)/2:(oh-ih)/2:color=black@0,setsar=1,fps=%3")
        .arg(s.width).arg(s.height).arg(fps);

    QStringList args;
    args << QStringLiteral("-hide_banner") << QStringLiteral("-y");

    // One input per clip. Gaps use lavfi sources and need no input.
    QVector<QVector<int>> inputFor(timeline.trackCount());
    int inputCount = 0;
    for (int ti : used) {
        for (const Clip& c : timeline.tracks()[ti].clips) {
            args << QStringLiteral("-i") << c.sourcePath;
            inputFor[ti].append(inputCount++);
        }
    }

    QStringList chains;
    for (int k = 0; k < used.size(); ++k) {
        const int ti = used[k];
        const Track& track = timeline.tracks()[ti];
        const bool overlay = k > 0;
        // Base gaps are opaque black. Overlay gaps are transparent so layers beneath show.
        const QString gapColor = overlay ? QStringLiteral("black@0") : QStringLiteral("black");

        int seg = 0;
        QString concatIn;
        qint64 cursor = 0;

        auto addGap = [&](qint64 gapMs) {
            const QString d = seconds(gapMs);
            chains << QStringLiteral("color=c=%1:s=%2:r=%3:d=%4,format=yuva420p[t%5v%6]")
                          .arg(gapColor, size, fps, d).arg(k).arg(seg);
            chains << QStringLiteral("anullsrc=r=48000:cl=stereo,atrim=duration=%1,asetpts=PTS-STARTPTS[t%2a%3]")
                          .arg(d).arg(k).arg(seg);
            concatIn += QStringLiteral("[t%1v%2][t%1a%2]").arg(k).arg(seg);
            ++seg;
        };

        for (int ci = 0; ci < track.clips.size(); ++ci) {
            const Clip& c = track.clips[ci];
            if (c.startMs > cursor)
                addGap(c.startMs - cursor);

            const int in = inputFor[ti][ci];
            QString video = QStringLiteral("[%1:v]trim=start=%2:end=%3,setpts=PTS-STARTPTS,%4")
                                .arg(in).arg(seconds(c.inMs)).arg(seconds(c.outMs)).arg(fit);
            if (const EffectInfo* fx = findEffect(c.effectId); fx && !fx->ffmpegFilter.isEmpty())
                video += QStringLiteral(",") + fx->ffmpegFilter;
            chains << video + QStringLiteral("[t%1v%2]").arg(k).arg(seg);

            if (track.muted || !c.hasAudio) {
                chains << QStringLiteral("anullsrc=r=48000:cl=stereo,atrim=duration=%1,asetpts=PTS-STARTPTS[t%2a%3]")
                              .arg(seconds(c.durationMs())).arg(k).arg(seg);
            } else {
                chains << QStringLiteral("[%1:a]atrim=start=%2:end=%3,asetpts=PTS-STARTPTS,"
                                         "aformat=sample_rates=48000:channel_layouts=stereo[t%4a%5]")
                              .arg(in).arg(seconds(c.inMs)).arg(seconds(c.outMs)).arg(k).arg(seg);
            }
            concatIn += QStringLiteral("[t%1v%2][t%1a%2]").arg(k).arg(seg);
            ++seg;
            cursor = c.endMs();
        }

        // Extend every track to the full timeline so the layers line up.
        if (cursor < total)
            addGap(total - cursor);

        chains << concatIn + QStringLiteral("concat=n=%1:v=1:a=1[tv%2][ta%2]").arg(seg).arg(k);
    }

    // Stack the video layers from bottom to top.
    QString current = QStringLiteral("tv0");
    for (int k = 1; k < used.size(); ++k) {
        const QString next = QStringLiteral("ov%1").arg(k);
        chains << QStringLiteral("[%1][tv%2]overlay=eof_action=pass:shortest=0[%3]")
                      .arg(current).arg(k).arg(next);
        current = next;
    }
    chains << QStringLiteral("[%1]format=yuv420p[vout]").arg(current);

    // Mix audio from all tracks.
    if (used.size() == 1) {
        chains << QStringLiteral("[ta0]anull[aout]");
    } else {
        QString mixIn;
        for (int k = 0; k < used.size(); ++k)
            mixIn += QStringLiteral("[ta%1]").arg(k);
        chains << mixIn + QStringLiteral("amix=inputs=%1:duration=longest:normalize=0[aout]").arg(used.size());
    }

    args << QStringLiteral("-filter_complex") << chains.join(';')
         << QStringLiteral("-map") << QStringLiteral("[vout]")
         << QStringLiteral("-map") << QStringLiteral("[aout]")
         << QStringLiteral("-c:v") << QStringLiteral("libx264")
         << QStringLiteral("-preset") << QStringLiteral("medium")
         << QStringLiteral("-crf") << QString::number(s.crf)
         << QStringLiteral("-pix_fmt") << QStringLiteral("yuv420p")
         << QStringLiteral("-c:a") << QStringLiteral("aac")
         << QStringLiteral("-b:a") << QStringLiteral("192k")
         << QStringLiteral("-movflags") << QStringLiteral("+faststart")
         << QStringLiteral("-progress") << QStringLiteral("pipe:1")
         << QStringLiteral("-nostats")
         << s.outputPath;
    return args;
}

ExportRunner::ExportRunner(QObject* parent) : QObject(parent)
{
    connect(&m_process, &QProcess::readyReadStandardOutput, this, &ExportRunner::onReadyRead);
    connect(&m_process, &QProcess::readyReadStandardError, this, [this] {
        m_stderrTail += QString::fromLocal8Bit(m_process.readAllStandardError());
        if (m_stderrTail.size() > 8000)
            m_stderrTail = m_stderrTail.right(8000);
    });
    connect(&m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &ExportRunner::onFinished);
}

bool ExportRunner::start(const QString& ffmpegPath, const QStringList& args, qint64 totalMs)
{
    if (isRunning() || totalMs <= 0)
        return false;
    m_totalMs = totalMs;
    m_stderrTail.clear();
    m_cancelled = false;
    m_process.start(ffmpegPath, args);
    return m_process.waitForStarted(10000);
}

void ExportRunner::cancel()
{
    if (isRunning()) {
        m_cancelled = true;
        m_process.kill();
    }
}

void ExportRunner::onReadyRead()
{
    while (m_process.canReadLine()) {
        const QString line = QString::fromLocal8Bit(m_process.readLine()).trimmed();
        // FFmpeg writes out_time_us (microseconds) despite older builds
        // labelling it out_time_ms with the same unit.
        if (line.startsWith(QLatin1String("out_time_us="))) {
            const qint64 us = line.mid(12).toLongLong();
            if (m_totalMs > 0)
                emit progressChanged(qBound(0.0, (us / 1000.0) / m_totalMs, 1.0));
        }
    }
}

void ExportRunner::onFinished(int exitCode, QProcess::ExitStatus status)
{
    if (m_cancelled) {
        emit finished(false, QStringLiteral("Export cancelled"));
    } else if (status != QProcess::NormalExit || exitCode != 0) {
        const QString tail = m_stderrTail.trimmed().right(600);
        emit finished(false, QStringLiteral("FFmpeg failed (exit %1):\n%2").arg(exitCode).arg(tail));
    } else {
        emit progressChanged(1.0);
        emit finished(true, QStringLiteral("Export complete"));
    }
}

} // namespace ashi
