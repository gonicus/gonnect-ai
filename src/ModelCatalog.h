#pragma once
#include "IAiPlugin.h"

namespace ModelCatalog {

inline constexpr char SileroVad[] = "silero_vad.onnx";
inline constexpr char ParakeetTdtV3Int8[] = "sherpa-onnx-nemo-parakeet-tdt-0.6b-v3-int8";

QHash<QString, QList<ModelEntry>> requiredModels();

}
