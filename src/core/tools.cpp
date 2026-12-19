#include "tools.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace ashi::tools {

QString find(const QString& name)
{
    const QString exe = name
#ifdef Q_OS_WIN
        + QStringLiteral(".exe")
#endif
        ;
    const QString bundled = QDir(QCoreApplication::applicationDirPath())
                                .filePath(QStringLiteral("tools/ffmpeg/bin/") + exe);
    if (QFileInfo::exists(bundled))
        return bundled;
    return QStandardPaths::findExecutable(name);
}

} // namespace ashi::tools
