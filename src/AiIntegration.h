#pragma once

#include <QObject>
#include "IAiPlugin.h"
#include "ITranscriber.h"

class AiIntegration : public QObject, public IAiPlugin, public ITranscriberFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IAiPlugin_iid)
    Q_INTERFACES(IAiPlugin ITranscriberFactory)

public:
    QString version() const override;
    QString modelPath() const override;
    QHash<QString, QList<ModelEntry>> requiredModels() const override;

    std::unique_ptr<ITranscriber>
    createTranscriber(ITranscriber::FinalResultCallback onFinalResult,
                      ITranscriber::PartialResultCallback onPartialResult, QString *description,
                      QString *error) const override;
};
