#include "AiIntegration.h"
#include "SherpaTranscriber.h"

QString AiIntegration::version() const
{
    return QStringLiteral(GONNECT_AI_VERSION);
}

std::unique_ptr<ITranscriber>
AiIntegration::createTranscriber(ITranscriber::FinalResultCallback onFinalResult,
                                           QString *description, QString *error) const
{
    return SherpaTranscriber::create(std::move(onFinalResult), description, error);
}
