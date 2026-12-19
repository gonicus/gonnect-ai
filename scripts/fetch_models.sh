#!/usr/bin/env bash
# Downloads models into models/. Without arguments: Silero VAD and the transcription model the
# plugin uses. For other names (without .tar.bz2) see
# https://github.com/k2-fsa/sherpa-onnx/releases/tag/asr-models
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
DEST="$ROOT/models"
BASE=https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models
mkdir -p "$DEST"

if [ $# -eq 0 ]; then
    set -- sherpa-onnx-nemo-parakeet-tdt-0.6b-v3-int8
fi

if [ ! -f "$DEST/silero_vad.onnx" ]; then
    echo "Downloading silero_vad.onnx"
    curl -fL --progress-bar -o "$DEST/silero_vad.onnx" "$BASE/silero_vad.onnx"
fi

for model in "$@"; do
    if [ -d "$DEST/$model" ]; then
        echo "$model is already there"
        continue
    fi
    echo "Downloading $model"
    curl -fL --progress-bar "$BASE/$model.tar.bz2" | tar -C "$DEST" -xj
done
