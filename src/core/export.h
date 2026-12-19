// Export pipeline: composites every track of a timeline into one MP4 via FFmpeg.
#pragma once

#include "timeline.h"

#include <QObject>
#include <QProcess>
#include <QStringList>

namespace ashi {

struct ExportSettings {
    int width = 1920;
    int height = 1080;
    double fps = 30.0;
    int crf = 20;                 // H.264 quality: lower is better, 18-23 typical
    QString outputPath;
};

// Builds the FFmpeg argument list for the whole timeline.
//  * The first non-empty track is the base layer; later tracks are overlaid on it
//    (their gaps are transparent, so lower tracks show through).
//  * Audio from all unmuted tracks is mixed; muted tracks are silent.
//  * Clips are scaled and letterboxed to the export size; effects apply per clip.
// Returns an empty list and sets *error on failure.
QStringList buildExportArgs(const Timeline& timeline, const ExportSettings& settings, QString* error);

class ExportRunner : public QObject {
    Q_OBJECT
public:
    explicit ExportRunner(QObject* parent = nullptr);
    bool start(const QString& ffmpegPath, const QStringList& args, qint64 totalMs);
    void cancel();
    bool isRunning() const { return m_process.state() != QProcess::NotRunning; }

signals:
    void progressChanged(double fraction);
    void finished(bool ok, const QString& message);

private slots:
    void onReadyRead();
    void onFinished(int exitCode, QProcess::ExitStatus status);

private:
    QProcess m_process;
    qint64 m_totalMs = 0;
    QString m_stderrTail;
    bool m_cancelled = false;
};

} // namespace ashi
