#include "effects.h"

namespace ashi {

const QVector<EffectInfo>& builtInEffects()
{
    static const QVector<EffectInfo> effects = {
        {QStringLiteral("none"), QStringLiteral("None"), QStringLiteral("Basic"), QString()},
        {QStringLiteral("film_grain"), QStringLiteral("Film Grain"), QStringLiteral("Cinematic"),
         QStringLiteral("noise=alls=14:allf=t+u")},
        {QStringLiteral("vignette"), QStringLiteral("Vignette"), QStringLiteral("Cinematic"),
         QStringLiteral("vignette=angle=PI/4")},
        {QStringLiteral("warm_film"), QStringLiteral("Warm Film"), QStringLiteral("Color"),
         QStringLiteral("eq=saturation=0.9:contrast=1.06,colorbalance=rs=0.08:bs=-0.06")},
        {QStringLiteral("cool_mono"), QStringLiteral("Cool Mono"), QStringLiteral("Color"),
         QStringLiteral("hue=s=0,colorbalance=bs=0.1:rs=-0.03")},
        {QStringLiteral("pixelate"), QStringLiteral("Pixelate"), QStringLiteral("Stylize"),
         QStringLiteral("scale=iw/24:ih/24:flags=neighbor,scale=iw*24:ih*24:flags=neighbor")},
    };
    return effects;
}

const EffectInfo* findEffect(const QString& id)
{
    for (const EffectInfo& e : builtInEffects())
        if (e.id == id)
            return &e;
    return nullptr;
}

} // namespace ashi
