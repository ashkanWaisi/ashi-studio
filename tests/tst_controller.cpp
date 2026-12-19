// Tests the ProjectController bridge that QML drives: import, edit, save,
// reopen, and asynchronous export with progress reporting.
#include "core/media_probe.h"
#include "core/tools.h"
#include "ui/project_controller.h"

#include <QFileInfo>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace ashi;

class ControllerTests : public QObject {
    Q_OBJECT

    QString m_ffmpeg;
    QString m_src;
    QTemporaryDir m_dir;

private slots:
    void initTestCase()
    {
        if (!m_dir.isValid())
            QFAIL("temp dir");
        m_ffmpeg = tools::find("ffmpeg");
        if (m_ffmpeg.isEmpty())
            QSKIP("FFmpeg not installed");
        m_src = m_dir.filePath("clip.mp4");
        QProcess gen;
        gen.start(m_ffmpeg, {"-hide_banner", "-loglevel", "error", "-y",
                             "-f", "lavfi", "-i", "testsrc=size=320x240:rate=25:duration=3",
                             "-f", "lavfi", "-i", "sine=duration=3",
                             "-c:v", "libx264", "-pix_fmt", "yuv420p", "-c:a", "aac",
                             "-shortest", m_src});
        QVERIFY(gen.waitForFinished(60000));
        QCOMPARE(gen.exitCode(), 0);
    }

    void importSplitSelectDelete()
    {
        ProjectController c;
        QVERIFY(c.importMedia(QUrl::fromLocalFile(m_src)));
        QCOMPARE(c.tracks().size(), 2);
        QVariantList clips = c.tracks().first().toMap()["clips"].toList();
        QCOMPARE(clips.size(), 1);
        QVERIFY(c.dirty());
        QVERIFY(c.durationMs() >= 2900 && c.durationMs() <= 3100);

        // Selecting by clicking then splitting at the playhead.
        c.selectClip(0, 0);
        QCOMPARE(c.selectedClip(), 0);
        c.setPlayheadMs(1000);
        c.splitAtPlayhead();
        clips = c.tracks().first().toMap()["clips"].toList();
        QCOMPARE(clips.size(), 2);

        // Split outside any selection is rejected, not silently ignored.
        c.clearSelection();
        c.setPlayheadMs(1500);
        c.splitAtPlayhead();
        QCOMPARE(c.tracks().first().toMap()["clips"].toList().size(), 2);

        // Delete the selected right half.
        c.selectClip(0, 1);
        c.deleteSelectedClip();
        QCOMPARE(c.tracks().first().toMap()["clips"].toList().size(), 1);
        QCOMPARE(c.selectedClip(), -1);
    }

    void selectionFollowsClipAfterMove()
    {
        ProjectController c;
        QVERIFY(c.importMedia(QUrl::fromLocalFile(m_src)));
        c.selectClip(0, 0);
        QVERIFY(c.moveClip(0, 0, 500));
        QCOMPARE(c.selectedTrack(), 0);
        QCOMPARE(c.selectedClip(), 0);   // still selected after the move
        QVERIFY(!c.moveClip(0, 0, -10)); // negative start rejected
    }

    void saveAndReopen()
    {
        const QString project = m_dir.filePath("edit.ashi");
        {
            ProjectController c;
            QVERIFY(c.importMedia(QUrl::fromLocalFile(m_src)));
            QVERIFY(c.saveProjectAs(QUrl::fromLocalFile(project)));
            QVERIFY(!c.dirty());
            QCOMPARE(c.projectPath(), project);
        }
        ProjectController reopened;
        QVERIFY(reopened.openProject(QUrl::fromLocalFile(project)));
        QCOMPARE(reopened.tracks().first().toMap()["clips"].toList().size(), 1);
        QVERIFY(!reopened.dirty());
    }

    void openRejectsBrokenFile()
    {
        const QString bad = m_dir.filePath("bad.ashi");
        QFile f(bad);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{ this is not json");
        f.close();
        ProjectController c;
        QSignalSpy msgs(&c, &ProjectController::message);
        QVERIFY(!c.openProject(QUrl::fromLocalFile(bad)));
        QCOMPARE(msgs.count(), 1);
        QVERIFY(msgs.takeFirst()[1].toBool()); // reported as an error
    }

    void importRejectsNonMedia()
    {
        const QString txt = m_dir.filePath("notes.txt");
        QFile f(txt);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("hello");
        f.close();
        ProjectController c;
        QVERIFY(!c.importMedia(QUrl::fromLocalFile(txt)));
        QCOMPARE(c.tracks().first().toMap()["clips"].toList().size(), 0);
    }

    void undoAndRedoEdits()
    {
        ProjectController c;
        QVERIFY(c.importMedia(QUrl::fromLocalFile(m_src)));   // edit 1
        c.selectClip(0, 0);
        c.setPlayheadMs(1000);
        c.splitAtPlayhead();                                   // edit 2
        QCOMPARE(c.tracks().first().toMap()["clips"].toList().size(), 2);

        c.undo();
        QCOMPARE(c.tracks().first().toMap()["clips"].toList().size(), 1);
        QVERIFY(c.canRedo());
        c.redo();
        QCOMPARE(c.tracks().first().toMap()["clips"].toList().size(), 2);

        c.undo();
        c.undo();                                              // back before the import
        QCOMPARE(c.tracks().first().toMap()["clips"].toList().size(), 0);
        QVERIFY(!c.canUndo());
    }

    void failedEditDoesNotCreateUndoStep()
    {
        ProjectController c;
        QVERIFY(c.importMedia(QUrl::fromLocalFile(m_src)));
        c.undo();                                              // clear history of the import
        QVERIFY(!c.canUndo());
        QVERIFY(!c.moveClip(0, 5, 0));                         // no such clip
        QVERIFY(!c.canUndo());
    }

    void asyncExportReportsProgressAndFinishes()
    {
        ProjectController c;
        QVERIFY(c.importMedia(QUrl::fromLocalFile(m_src)));
        c.selectClip(0, 0);
        c.setSelectedEffect("warm_film");

        const QString out = m_dir.filePath("final");
        QSignalSpy finished(&c, &ProjectController::message);
        QVERIFY(c.exportTimeline(QUrl::fromLocalFile(out), 640, 360, 25.0, 23));
        QVERIFY(c.exporting());

        QTRY_VERIFY_WITH_TIMEOUT(!c.exporting(), 120000);
        const QString result = out + ".mp4";
        QVERIFY(QFileInfo::exists(result));

        const MediaInfo info = probeMedia(result);
        QVERIFY2(info.ok, qPrintable(info.error));
        QCOMPARE(info.width, 640);
        QCOMPARE(info.height, 360);
        QCOMPARE(c.exportProgress(), 1.0);

        // The last message should be the success text, not an error.
        QVERIFY(finished.count() >= 2);
        const QList<QVariant> last = finished.last();
        QVERIFY(!last[1].toBool());
    }
};

QTEST_MAIN(ControllerTests)
#include "tst_controller.moc"
