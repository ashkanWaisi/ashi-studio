#include "core/effects.h"
#include "core/export.h"
#include "core/media_probe.h"
#include "core/project.h"
#include "core/timeline.h"
#include "core/tools.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

using namespace ashi;

class CoreTests : public QObject {
    Q_OBJECT

private slots:
    // ---- Timeline rules ---------------------------------------------------
    void addClipAppendsAfterLast()
    {
        Timeline tl;
        const int t = tl.addTrack("V1");
        QVERIFY(!tl.addClip(t, "a.mp4", 5000, true).isEmpty());
        QVERIFY(!tl.addClip(t, "b.mp4", 3000, true).isEmpty());
        QCOMPARE(tl.tracks()[t].clips[1].startMs, 5000);
        QCOMPARE(tl.durationMs(), 8000);
    }

    void overlappingAddIsRejected()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 5000, true, 0);
        QVERIFY(tl.addClip(t, "b.mp4", 1000, true, 4000).isEmpty());
        QVERIFY(!tl.addClip(t, "b.mp4", 1000, true, 5000).isEmpty()); // touching is fine
    }

    void moveRejectsOverlapAndKeepsSort()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 2000, true, 0);
        tl.addClip(t, "b.mp4", 2000, true, 4000);
        QVERIFY(!tl.moveClip(t, 0, 3500));       // would overlap b
        QVERIFY(tl.moveClip(t, 0, 6000));        // [6000,8000) is clear of b [4000,6000)
        QCOMPARE(tl.tracks()[t].clips[0].sourcePath, QString("b.mp4"));
        QCOMPARE(tl.tracks()[t].clips[1].startMs, 6000);
    }

    void trimOutShortensAndRespectsSource()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 10000, true, 0);
        QVERIFY(tl.trimClip(t, 0, Timeline::TrimEdge::Out, -4000));
        QCOMPARE(tl.tracks()[t].clips[0].durationMs(), 6000);
        QVERIFY(tl.trimClip(t, 0, Timeline::TrimEdge::Out, 1000));   // back to 7000, still inside source
        QVERIFY(!tl.trimClip(t, 0, Timeline::TrimEdge::Out, 5000));  // 12000 is beyond the 10000 source
        QVERIFY(tl.trimClip(t, 0, Timeline::TrimEdge::Out, -6000));  // leaves 1000 ms, valid
        QVERIFY(!tl.trimClip(t, 0, Timeline::TrimEdge::Out, -1000)); // would make it empty
    }

    void trimInMovesStartAndKeepsMediaAligned()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 10000, true, 2000);
        QVERIFY(tl.trimClip(t, 0, Timeline::TrimEdge::In, 1500));
        const Clip& c = tl.tracks()[t].clips[0];
        QCOMPARE(c.inMs, 1500);
        QCOMPARE(c.startMs, 3500);
        QCOMPARE(c.outMs, 10000);
        QVERIFY(!tl.trimClip(t, 0, Timeline::TrimEdge::In, -2000)); // in point before 0
    }

    void splitProducesContiguousHalves()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 8000, true, 0);
        const int right = tl.splitClipAt(t, 0, 3000);
        QCOMPARE(right, 1);
        const auto& clips = tl.tracks()[t].clips;
        QCOMPARE(clips[0].durationMs(), 3000);
        QCOMPARE(clips[1].startMs, 3000);
        QCOMPARE(clips[1].inMs, 3000);
        QCOMPARE(clips[1].endMs(), 8000);
        QCOMPARE(tl.splitClipAt(t, 0, 0), -1);     // at the start: no-op
        QCOMPARE(tl.splitClipAt(t, 0, 3000), -1);  // at the end of left half: no-op
    }

    void clipIndexAtUsesHalfOpenRange()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 1000, true, 0);
        QCOMPARE(tl.clipIndexAt(t, 0), 0);
        QCOMPARE(tl.clipIndexAt(t, 999), 0);
        QCOMPARE(tl.clipIndexAt(t, 1000), -1);
    }

    void jsonRoundTripPreservesTimeline()
    {
        Timeline tl;
        const int t = tl.addTrack("Main");
        tl.addClip(t, "/media/a.mp4", 6000, true, 0);
        tl.splitClipAt(t, 0, 2000);
        tl.setClipEffect(t, 1, "vignette");
        QString err;
        Timeline back = Timeline::fromJson(tl.toJson(), &err);
        QVERIFY2(err.isEmpty(), qPrintable(err));
        QCOMPARE(back.trackCount(), 1);
        QCOMPARE(back.tracks()[0].name, QString("Main"));
        QCOMPARE(back.tracks()[0].clips.size(), 2);
        QCOMPARE(back.tracks()[0].clips[1].effectId, QString("vignette"));
        QCOMPARE(back.durationMs(), 6000);
    }

    void fromJsonRejectsOverlaps()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 4000, true, 0);
        QJsonObject good = tl.toJson();
        QJsonArray clips = good["tracks"].toArray()[0].toObject()["clips"].toArray();
        QJsonObject dup = clips[0].toObject();
        dup["startMs"] = 1000; // overlaps the original
        clips.append(dup);
        QJsonObject track = good["tracks"].toArray()[0].toObject();
        track["clips"] = clips;
        good["tracks"] = QJsonArray{track};
        QString err;
        Timeline::fromJson(good, &err);
        QVERIFY(!err.isEmpty());
    }

    // ---- Project file -----------------------------------------------------
    void projectSaveAndLoad()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("demo.ashi");

        Project p;
        p.settings.name = "Demo";
        p.settings.width = 1280;
        p.settings.height = 720;
        p.settings.fps = 25.0;
        const int t = p.timeline.addTrack();
        p.timeline.addClip(t, "/x/clip.mov", 4000, false, 0);

        QString err;
        QVERIFY2(saveProject(p, path, &err), qPrintable(err));

        Project back;
        QVERIFY2(loadProject(path, back, &err), qPrintable(err));
        QCOMPARE(back.settings.width, 1280);
        QCOMPARE(back.settings.fps, 25.0);
        QCOMPARE(back.timeline.durationMs(), 4000);
    }

    void loadRejectsUnknownVersion()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("future.ashi");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"formatVersion": 999, "timeline": {"tracks": []}})");
        f.close();
        Project p;
        QString err;
        QVERIFY(!loadProject(path, p, &err));
        QVERIFY(err.contains("version"));
    }

    // ---- Probe parsing ----------------------------------------------------
    void probeParsesVideoWithAudio()
    {
        const QByteArray json = R"({
            "streams": [
                {"codec_type": "video", "width": 1920, "height": 1080,
                 "avg_frame_rate": "30000/1001", "r_frame_rate": "30/1", "disposition": {"attached_pic": 0}},
                {"codec_type": "audio"}
            ],
            "format": {"duration": "12.345"}
        })";
        const MediaInfo info = parseProbeJson(json);
        QVERIFY(info.ok);
        QCOMPARE(info.width, 1920);
        QCOMPARE(info.height, 1080);
        QVERIFY(qAbs(info.fps - 29.97) < 0.01);
        QCOMPARE(info.durationMs, 12345);
        QVERIFY(info.hasAudio);
    }

    void probeIgnoresCoverArt()
    {
        const QByteArray json = R"({
            "streams": [
                {"codec_type": "video", "width": 300, "height": 300, "disposition": {"attached_pic": 1}},
                {"codec_type": "audio"}
            ],
            "format": {"duration": "200.0"}
        })";
        const MediaInfo info = parseProbeJson(json);
        QVERIFY(info.ok);
        QVERIFY(!info.hasVideo);
        QVERIFY(info.hasAudio);
    }

    void probeRejectsGarbage()
    {
        QVERIFY(!parseProbeJson("not json").ok);
    }

    // ---- Effects and export graph ----------------------------------------
    void effectRegistryLookup()
    {
        QVERIFY(findEffect("film_grain") != nullptr);
        QVERIFY(findEffect("missing") == nullptr);
        QVERIFY(findEffect("none")->ffmpegFilter.isEmpty());
    }

    void exportArgsIncludeGapFillAndEffects()
    {
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, "a.mp4", 4000, true, 1000); // 1 s gap at start
        tl.setClipEffect(t, 0, "film_grain");

        ExportSettings s;
        s.width = 1280;
        s.height = 720;
        s.fps = 30;
        s.outputPath = "out.mp4";
        QString err;
        const QStringList args = buildExportArgs(tl, s, &err);
        QVERIFY2(!args.isEmpty(), qPrintable(err));

        const QString graph = args[args.indexOf("-filter_complex") + 1];
        QVERIFY(graph.contains("color=c=black"));          // gap video
        QVERIFY(graph.contains("noise=alls=14"));          // effect applied
        QVERIFY(graph.contains("concat=n=2:v=1:a=1"));
        QCOMPARE(args.last(), QString("out.mp4"));
        QVERIFY(args.contains("libx264"));
    }

    void exportRejectsEmptyTimeline()
    {
        Timeline tl;
        tl.addTrack();
        ExportSettings s;
        s.outputPath = "x.mp4";
        QString err;
        QVERIFY(buildExportArgs(tl, s, &err).isEmpty());
        QVERIFY(!err.isEmpty());
    }

    // ---- Compositing: a higher track covers the one below ----------------------
    void exportCompositesOverlayOverBase()
    {
        const QString ffmpeg = tools::find("ffmpeg");
        if (ffmpeg.isEmpty())
            QSKIP("FFmpeg is not installed");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString red = dir.filePath("red.mp4");
        const QString blue = dir.filePath("blue.mp4");
        const QString out = dir.filePath("comp.mp4");
        for (const auto& [path, colour] : {std::pair<QString, QString>{red, "red"}, {blue, "blue"}}) {
            QProcess gen;
            gen.start(ffmpeg, {"-hide_banner", "-loglevel", "error", "-y",
                               "-f", "lavfi", "-i", QString("color=c=%1:s=320x240:r=25:d=3").arg(colour),
                               "-c:v", "libx264", "-pix_fmt", "yuv420p", path});
            QVERIFY(gen.waitForFinished(60000));
            QCOMPARE(gen.exitCode(), 0);
        }

        // Base: red for 0-3 s. Overlay: blue for 1-3 s, so 0-1 s shows red beneath.
        Timeline tl;
        const int base = tl.addTrack("Base");
        const int top = tl.addTrack("Top");
        tl.addClip(base, red, 3000, false, 0);
        tl.addClip(top, blue, 3000, false, 1000);
        QVERIFY(tl.trimClip(top, 0, Timeline::TrimEdge::Out, -1000));

        ExportSettings s;
        s.width = 320;
        s.height = 240;
        s.fps = 25;
        s.outputPath = out;
        QString err;
        const QStringList args = buildExportArgs(tl, s, &err);
        QVERIFY2(!args.isEmpty(), qPrintable(err));

        QProcess render;
        render.start(ffmpeg, args);
        QVERIFY(render.waitForFinished(120000));
        QVERIFY2(render.exitCode() == 0, qPrintable(QString::fromLocal8Bit(render.readAllStandardError()).right(800)));

        struct Rgb { int r, g, b; };
        auto centrePixel = [&](double atSeconds) -> Rgb {
            QProcess grab;
            grab.start(ffmpeg, {"-v", "error", "-ss", QString::number(atSeconds, 'f', 3), "-i", out,
                                "-frames:v", "1", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"});
            grab.waitForFinished(60000);
            const QByteArray raw = grab.readAllStandardOutput();
            const int w = 320, h = 240;
            if (raw.size() < w * h * 3) return {-1, -1, -1};
            const int offset = ((h / 2) * w + w / 2) * 3;
            return {static_cast<uchar>(raw[offset]), static_cast<uchar>(raw[offset + 1]),
                    static_cast<uchar>(raw[offset + 2])};
        };

        const Rgb beneath = centrePixel(0.5);  // only the base layer is present: red
        QVERIFY2(beneath.r > 150 && beneath.b < 90, qPrintable(QString("r%1 g%2 b%3").arg(beneath.r).arg(beneath.g).arg(beneath.b)));
        const Rgb covered = centrePixel(2.0);  // the overlay is on top: blue
        QVERIFY2(covered.b > 150 && covered.r < 90, qPrintable(QString("r%1 g%2 b%3").arg(covered.r).arg(covered.g).arg(covered.b)));
    }

    // ---- End to end: real FFmpeg -------------------------------------------
    void endToEndTrimGapEffectExport()
    {
        const QString ffmpeg = tools::find("ffmpeg");
        const QString ffprobe = tools::find("ffprobe");
        if (ffmpeg.isEmpty() || ffprobe.isEmpty())
            QSKIP("FFmpeg is not installed; skipping end-to-end export test");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString src = dir.filePath("source.mp4");
        const QString out = dir.filePath("export.mp4");

        // Two-second synthetic source with a tone track.
        QProcess gen;
        gen.start(ffmpeg, {"-hide_banner", "-loglevel", "error", "-y",
                           "-f", "lavfi", "-i", "testsrc=size=640x360:rate=25:duration=2",
                           "-f", "lavfi", "-i", "sine=frequency=440:duration=2",
                           "-c:v", "libx264", "-pix_fmt", "yuv420p", "-c:a", "aac",
                           "-shortest", src});
        QVERIFY(gen.waitForFinished(60000));
        QCOMPARE(gen.exitCode(), 0);

        const MediaInfo probed = probeMedia(src);
        QVERIFY2(probed.ok, qPrintable(probed.error));
        QCOMPARE(probed.width, 640);
        QVERIFY(probed.hasAudio);

        // Source is 2 s. Placed at 1.0 s, then trimmed 0.5 s from the in point
        // (which moves the start with it, so it lands at 1.5 s) and 0.5 s from
        // the out point. Result: 1.5 s gap, then a 1.0 s clip = 2.5 s total.
        Timeline tl;
        const int t = tl.addTrack();
        tl.addClip(t, src, probed.durationMs, true, 1000);
        QVERIFY(tl.trimClip(t, 0, Timeline::TrimEdge::In, 500));
        QVERIFY(tl.trimClip(t, 0, Timeline::TrimEdge::Out, -500));
        tl.setClipEffect(t, 0, "vignette");
        const qint64 total = tl.durationMs();
        QCOMPARE(tl.tracks()[t].clips[0].startMs, 1500);
        QCOMPARE(total, 2500);

        ExportSettings s;
        s.width = 640;
        s.height = 360;
        s.fps = 25;
        s.outputPath = out;
        QString err;
        const QStringList args = buildExportArgs(tl, s, &err);
        QVERIFY2(!args.isEmpty(), qPrintable(err));

        QProcess render;
        render.start(ffmpeg, args);
        QVERIFY(render.waitForFinished(120000));
        QVERIFY2(render.exitCode() == 0, qPrintable(QString::fromLocal8Bit(render.readAllStandardError()).right(800)));

        const MediaInfo result = probeMedia(out);
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(result.width, 640);
        QCOMPARE(result.height, 360);
        QVERIFY(result.hasAudio);
        // Duration should be the timeline length within codec rounding.
        QVERIFY(qAbs(result.durationMs - total) < 150);
    }
};

QTEST_MAIN(CoreTests)
#include "tst_core.moc"
