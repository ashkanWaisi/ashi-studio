// ASHI Studio - project document and .ashi file format (versioned JSON).
#pragma once

#include "timeline.h"

#include <QString>

namespace ashi {

struct ProjectSettings {
    QString name = QStringLiteral("Untitled");
    int width = 1920;
    int height = 1080;
    double fps = 30.0;
};

struct Project {
    static constexpr int FormatVersion = 1;

    ProjectSettings settings;
    Timeline timeline;
};

bool saveProject(const Project& project, const QString& path, QString* error);
bool loadProject(const QString& path, Project& out, QString* error);

} // namespace ashi
