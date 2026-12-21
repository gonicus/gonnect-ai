#include "AiIntegration.h"
#include "SherpaTranscriber.h"

QString AiIntegration::version() const
{
    return QStringLiteral(GONNECT_AI_VERSION);
}

std::unique_ptr<ITranscriber>
AiIntegration::createTranscriber(ITranscriber::FinalResultCallback onFinalResult,
                                 ITranscriber::PartialResultCallback onPartialResult,
                                 QString *description, QString *error) const
{
    return SherpaTranscriber::create(std::move(onFinalResult), std::move(onPartialResult),
                                     description, error);
}
