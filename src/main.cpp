#include "ui/project_controller.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>
#include <QtGlobal>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("ASHI Studio"));
    QGuiApplication::setOrganizationName(QStringLiteral("ASHI"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    // The Basic style is fully custom-drawn, which the glass design needs.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    ashi::ProjectController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("project"), &controller);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    engine.loadFromModule(QStringLiteral("AshiStudio"), QStringLiteral("Main"));
#else
    // Qt 6.4 has no loadFromModule(). Try the resource locations the module
    // is generated under, in order, and use the first that loads.
    const char* candidates[] = {
        "qrc:/AshiStudio/qml/Main.qml",
        "qrc:/AshiStudio/Main.qml",
    };
    for (const char* url : candidates) {
        engine.load(QUrl(QString::fromLatin1(url)));
        if (!engine.rootObjects().isEmpty())
            break;
    }
#endif
    if (engine.rootObjects().isEmpty())
        return 1;

    // CI smoke test: load the UI, then exit cleanly.
    if (qEnvironmentVariableIsSet("ASHI_SMOKE_TEST")) {
        QTimer::singleShot(1500, &app, &QCoreApplication::quit);
    }

    // Developer hook: render the window to a PNG, optionally with a demo clip.
    if (qEnvironmentVariableIsSet("ASHI_SCREENSHOT")) {
        const QString out = qEnvironmentVariable("ASHI_SCREENSHOT");
        const QString demo = qEnvironmentVariable("ASHI_DEMO_MEDIA");
        QTimer::singleShot(800, &app, [&controller, demo] {
            if (!demo.isEmpty()) {
                controller.importMedia(QUrl::fromLocalFile(demo));
                controller.importMedia(QUrl::fromLocalFile(demo));
                controller.selectClip(0, 0);
                controller.setPlayheadMs(1200);
            }
        });
        QTimer::singleShot(2200, &app, [&engine, out, &app] {
            auto* w = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
            if (w)
                w->grabWindow().save(out);
            app.quit();
        });
    }
    return app.exec();
}
