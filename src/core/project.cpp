#include "project.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace ashi {

bool saveProject(const Project& project, const QString& path, QString* error)
{
    QJsonObject root;
    root["formatVersion"] = Project::FormatVersion;
    root["application"] = QStringLiteral("ASHI Studio");
    QJsonObject s;
    s["name"] = project.settings.name;
    s["width"] = project.settings.width;
    s["height"] = project.settings.height;
    s["fps"] = project.settings.fps;
    root["settings"] = s;
    root["timeline"] = project.timeline.toJson();

    // QSaveFile writes to a temporary file and renames it on commit, so a
    // crash mid-save cannot leave a truncated project behind.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool loadProject(const QString& path, Project& out, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (doc.isNull() || !doc.isObject()) {
        if (error) *error = QStringLiteral("Not a valid project file: %1").arg(parseError.errorString());
        return false;
    }
    const QJsonObject root = doc.object();
    const int version = root.value("formatVersion").toInt(-1);
    if (version < 1 || version > Project::FormatVersion) {
        if (error) *error = QStringLiteral("Unsupported project format version %1").arg(version);
        return false;
    }

    Project p;
    const QJsonObject s = root.value("settings").toObject();
    p.settings.name = s.value("name").toString(QFileInfo(path).completeBaseName());
    p.settings.width = s.value("width").toInt(1920);
    p.settings.height = s.value("height").toInt(1080);
    p.settings.fps = s.value("fps").toDouble(30.0);

    QString timelineError;
    p.timeline = Timeline::fromJson(root.value("timeline").toObject(), &timelineError);
    if (!timelineError.isEmpty()) {
        if (error) *error = timelineError;
        return false;
    }
    out = p;
    return true;
}

} // namespace ashi
