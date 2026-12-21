# GOnnect AI

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

AI integration for the GOnnect unified communication client.

## Getting Started

### Prerequisites

- [Sherpa](https://github.com/k2-fsa/sherpa-onnx) (latest stable)

### Development build

Use the distrobox from GOnnect, it has the required dependencies.

```bash
git submodule update --init
scripts/build_sherpa.sh /usr
scripts/fetch_models.sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
```

### Building flatpak

```bash
flatpak-builder build --default-branch=3 --user --force-clean --repo=repo --disable-rofiles-fuse resources/flatpak/de.gonicus.gonnect.plugin.Ai.yml
```
