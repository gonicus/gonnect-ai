#!/usr/bin/env bash
# Builds sherpa-onnx from source against an existing ONNX Runtime and installs it into
# external/sherpa-onnx, where CMakeLists.txt looks for it.
#
#   scripts/build_sherpa.sh /path/to/onnxruntime-linux-x64-1.32.0 [v2.0.4]
#
set -euo pipefail
ORT=${1:?path to the ONNX Runtime required}
VERSION=${2:-v2.0.4}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
ORT=$(cd "$ORT" && pwd)
DEST="$ROOT/external/sherpa-onnx"
WORK="$ROOT/external/sherpa-onnx-src"

inc="$ORT/include"
[ -f "$inc/onnxruntime_cxx_api.h" ] || inc="$ORT/include/onnxruntime"
[ -f "$inc/onnxruntime_cxx_api.h" ] || { echo "onnxruntime_cxx_api.h not found in $ORT/include" >&2; exit 1; }
lib="$ORT/lib"
[ -e "$lib/libonnxruntime.so" ] || lib="$ORT/lib64"
[ -e "$lib/libonnxruntime.so" ] || { echo "libonnxruntime.so not found in $ORT/lib" >&2; exit 1; }

if [ ! -d "$WORK/.git" ]; then
    git clone --depth 1 --branch "$VERSION" https://github.com/k2-fsa/sherpa-onnx.git "$WORK"
fi

export SHERPA_ONNXRUNTIME_INCLUDE_DIR="$inc"
export SHERPA_ONNXRUNTIME_LIB_DIR="$lib"
cmake -S "$WORK" -B "$WORK/build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$DEST" \
    -DBUILD_SHARED_LIBS=ON \
    -DSHERPA_ONNX_ENABLE_TTS=ON \
    -DSHERPA_ONNX_ENABLE_PORTAUDIO=OFF \
    -DSHERPA_ONNX_ENABLE_WEBSOCKET=OFF \
    -DSHERPA_ONNX_ENABLE_BINARY=OFF \
    -DSHERPA_ONNX_ENABLE_PYTHON=OFF \
    -DSHERPA_ONNX_ENABLE_TESTS=OFF \
    -DSHERPA_ONNX_ENABLE_C_API=ON \
    -DSHERPA_ONNX_ENABLE_CHECK=OFF
cmake --build "$WORK/build"
rm -rf "$DEST"
cmake --install "$WORK/build"
echo "$VERSION (ORT $ORT)" > "$DEST/VERSION"
echo "sherpa-onnx $VERSION (against $ORT) is in $DEST"
