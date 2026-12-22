#include "ITranscriber.h"
#include "ModelCatalog.h"
#include "ModelLocator.h"

namespace {

const QString AsrModelsBaseUrl =
        QStringLiteral("https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/");

ModelEntry sileroVad()
{
    ModelEntry model;
    model.id = QString::fromLatin1(ModelCatalog::SileroVad);
    model.displayName = QStringLiteral("Silero VAD");
    model.license = QStringLiteral("MIT");
    model.url = QUrl(AsrModelsBaseUrl + model.id);
    model.downloadSize = 643854;
    model.sha256 =
            QStringLiteral("9e2449e1087496d8d4caba907f23e0bd3f78d91fa552479bb9c23ac09cbb1fd6");
    return model;
}

ModelEntry parakeetTdtV3Int8()
{
    ModelEntry model;
    model.id = QString::fromLatin1(ModelCatalog::ParakeetTdtV3Int8);
    model.displayName = QStringLiteral("NVIDIA Parakeet TDT 0.6B v3 (int8, 25 languages)");
    model.license = QStringLiteral("CC-BY-4.0");
    model.url = QUrl(AsrModelsBaseUrl + model.id + QStringLiteral(".tar.bz2"));
    model.archive = true;
    model.downloadSize = 488251891;
    model.sha256 =
            QStringLiteral("a2bc508667e1016024d4a335627c1f3d866a0b9e70a2279fed299b18e756e3d1");
    return model;
}

QList<ModelEntry> withInstalledPaths(QList<ModelEntry> models)
{
    for (auto &model : models) {
        model.installedPath = locateModel(model.id);
    }

    return models;
}

}

QHash<QString, QList<ModelEntry>> ModelCatalog::requiredModels()
{
    return {
        { QStringLiteral(ITranscriberFactory_iid),
          withInstalledPaths({ parakeetTdtV3Int8(), sileroVad() }) },
    };
}
