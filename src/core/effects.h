// Built-in effect registry. Each effect maps to an FFmpeg filter fragment
// applied to a clip's video during export.
#pragma once

#include <QString>
#include <QVector>

namespace ashi {

struct EffectInfo {
    QString id;
    QString displayName;
    QString category;
    QString ffmpegFilter;   // empty for "none"
};

const QVector<EffectInfo>& builtInEffects();
const EffectInfo* findEffect(const QString& id);

} // namespace ashi
