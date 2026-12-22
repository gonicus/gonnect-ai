#pragma once

#include <QString>

// Finds model files in these locations:
//   * GONNECT_AI_MODELS_DIR environment variable
//   * XDG Application Data Dir
QString locateModel(const QString &relativePath);

QString modelPath();
QString modelSearchPath();
