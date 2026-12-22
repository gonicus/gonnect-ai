#include "ModelLocator.h"
#include "ModelCatalog.h"
#include "SherpaTranscriber.h"

namespace {

const char *const ModelName = ModelCatalog::ParakeetTdtV3Int8;
const char *const VadModelName = ModelCatalog::SileroVad;

} // namespace

std::unique_ptr<ITranscriber>
SherpaTranscriber::create(ITranscriber::FinalResultCallback onFinalResult,
                          ITranscriber::PartialResultCallback onPartialResult, QString *description,
                          QString *error)
{
    static_assert(AsrEngine::SampleRate == ITranscriber::SampleRate);

    const QString modelDir = locateModel(ModelName);
    const QString vadModel = locateModel(VadModelName);
    if (modelDir.isEmpty() || vadModel.isEmpty()) {
        *error = QStringLiteral("%1 and %2 not found in %3")
                         .arg(ModelName, VadModelName, modelSearchPath());
        return nullptr;
    }

    std::string errorText;
    auto spec = detectModel(modelDir.toStdString(), "auto", &errorText);
    if (!spec) {
        *error = QString::fromStdString(errorText);
        return nullptr;
    }

    spec->vadModel = vadModel.toStdString();
    spec->threads = 2;
    spec->partials = true;
    *description = QString::fromStdString(spec->describe());

    AsrEngine::Callbacks callbacks;
    callbacks.final = [onFinalResult](const std::string &text, double start, double end) {
        onFinalResult(QString::fromStdString(text), start, end);
    };
    callbacks.partial = [onPartialResult](const std::string &text) {
        onPartialResult(QString::fromStdString(text));
    };

    auto engine = AsrEngine::create(*spec, std::move(callbacks), &errorText);
    if (!engine) {
        *error = QString::fromStdString(errorText);
        return nullptr;
    }

    return std::make_unique<SherpaTranscriber>(std::move(engine));
}

SherpaTranscriber::SherpaTranscriber(std::unique_ptr<AsrEngine> engine)
    : m_engine(std::move(engine))
{
}

void SherpaTranscriber::accept(const float *samples, int count)
{
    m_engine->accept(samples, count);
}

void SherpaTranscriber::flush()
{
    m_engine->flush();
}
