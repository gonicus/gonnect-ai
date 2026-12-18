#include <algorithm>
#include <cctype>
#include <filesystem>
#include <vector>
#include "ModelSpec.h"

namespace fs = std::filesystem;

namespace {

std::string lower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool contains(const std::string &haystack, const char *needle)
{
    return haystack.find(needle) != std::string::npos;
}

// The *.onnx file in dir whose name starts with prefix. int8 variants win (much faster on the
// CPU), among equals the shortest name, which skips e.g. "-chunk-16-left-64" variants.
std::string pick(const std::vector<std::string> &files, const std::string &dir, const char *prefix)
{
    std::vector<std::string> hits;
    for (const auto &f : files) {
        if (f.starts_with(prefix)) {
            hits.push_back(f);
        }
    }
    if (hits.empty()) {
        return { };
    }

    std::sort(hits.begin(), hits.end(), [](const std::string &a, const std::string &b) {
        const bool aInt8 = contains(a, "int8");
        const bool bInt8 = contains(b, "int8");
        if (aInt8 != bInt8) {
            return aInt8;
        }
        if (a.size() != b.size()) {
            return a.size() < b.size();
        }
        return a < b;
    });

    return (fs::path(dir) / hits.front()).string();
}

} // namespace

std::string ModelSpec::describe() const
{
    std::string s =
            name + " [" + family + (kind == Kind::Online ? ", streaming" : ", VAD+offline") + "]";
    return s;
}

std::optional<ModelSpec> detectModel(const std::string &dirIn, const std::string &mode,
                                     std::string *error)
{
    const auto fail = [error](std::string msg) -> std::optional<ModelSpec> {
        if (error) {
            *error = std::move(msg);
        }
        return std::nullopt;
    };

    std::error_code ec;
    const fs::path dir = fs::canonical(dirIn, ec);
    if (ec || !fs::is_directory(dir)) {
        return fail("not a directory: " + dirIn);
    }

    std::vector<std::string> onnxFiles;
    for (const auto &entry : fs::directory_iterator(dir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".onnx") {
            onnxFiles.push_back(entry.path().filename().string());
        }
    }

    ModelSpec spec;
    spec.dir = dir.string();
    spec.name = dir.filename().string();
    spec.tokens = (dir / "tokens.txt").string();
    if (!fs::exists(spec.tokens)) {
        return fail("tokens.txt missing in " + spec.dir);
    }

    const std::string n = lower(spec.name);
    bool streaming = contains(n, "streaming");
    if (mode == "online") {
        streaming = true;
    } else if (mode == "offline") {
        streaming = false;
    }
    spec.kind = streaming ? ModelSpec::Kind::Online : ModelSpec::Kind::Offline;

    const bool nemo = contains(n, "nemo") || contains(n, "parakeet");
    spec.encoder = pick(onnxFiles, spec.dir, "encoder");
    spec.decoder = pick(onnxFiles, spec.dir, "decoder");
    spec.joiner = pick(onnxFiles, spec.dir, "joiner");

    if (!spec.encoder.empty() && !spec.decoder.empty() && !spec.joiner.empty()) {
        spec.family = (!streaming && nemo) ? "nemo_transducer" : "transducer";
        return spec;
    }
    if (!spec.joiner.empty()) {
        return fail("incomplete transducer (encoder/decoder/joiner) in " + spec.dir);
    }

    if (!spec.encoder.empty() && !spec.decoder.empty()) {
        if (contains(n, "whisper") && !streaming) {
            spec.family = "whisper";
            return spec;
        }
        return fail("encoder/decoder model without joiner is only supported for Whisper: "
                    + spec.name);
    }

    spec.encoder.clear();
    spec.decoder.clear();
    spec.model = pick(onnxFiles, spec.dir, "model");
    if (spec.model.empty()) {
        return fail("no known model (encoder/decoder/joiner or model*.onnx) in " + spec.dir);
    }

    if (streaming) {
        spec.family = nemo ? "nemo_ctc" : "zipformer2_ctc";
    } else if (contains(n, "sense-voice") || contains(n, "sensevoice")) {
        spec.family = "sense_voice";
    } else if (nemo) {
        spec.family = "nemo_ctc";
    } else {
        return fail("unknown offline model family: " + spec.name);
    }

    return spec;
}
