#include "AiIntegration.h"
#include "SherpaTranscriber.h"
#include "ModelCatalog.h"
#include "ModelLocator.h"

QString AiIntegration::version() const
{
    return QStringLiteral(GONNECT_AI_VERSION);
}

QString AiIntegration::modelPath() const
{
    return ::modelPath();
}

QHash<QString, QList<ModelEntry>> AiIntegration::requiredModels() const
{
    return ModelCatalog::requiredModels();
}

std::unique_ptr<ITranscriber>
AiIntegration::createTranscriber(ITranscriber::FinalResultCallback onFinalResult,
                                 ITranscriber::PartialResultCallback onPartialResult,
                                 QString *description, QString *error) const
{
    return SherpaTranscriber::create(std::move(onFinalResult), std::move(onPartialResult),
                                     description, error);
}
