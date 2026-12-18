#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QStandardPaths>
#include "ModelLocator.h"

namespace {

QStringList searchDirs()
{
    QStringList dirs;

    const QString fromEnvironment = qEnvironmentVariable("GONNECT_AI_MODELS_DIR");
    if (!fromEnvironment.isEmpty()) {
        dirs.append(fromEnvironment);
    }

    const QString modelLocation = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!modelLocation.isEmpty()) {
        dirs.append(modelLocation);
    }

    return dirs;
}

} // namespace

QString locateModel(const QString &relativePath)
{
    const auto sdirs = searchDirs();
    for (const auto &dir : std::as_const(sdirs)) {
        const QString path = QDir(dir).filePath(relativePath);
        if (QFileInfo::exists(path)) {
            return path;
        }
    }

    return { };
}

QString modelSearchPath()
{
    return searchDirs().join(QLatin1Char(':'));
}
