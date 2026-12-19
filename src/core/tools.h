// Locates the FFmpeg command-line tools bundled with the app or found on PATH.
#pragma once

#include <QString>

namespace ashi::tools {

// Looks for <appdir>/tools/ffmpeg/bin/<name>(.exe) first, then PATH.
// Returns an empty string when the tool cannot be found.
QString find(const QString& name);

} // namespace ashi::tools
