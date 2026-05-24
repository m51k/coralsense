#ifndef MODELINFERENCE_H
#define MODELINFERENCE_H

#include <QString>
#include <QImage>
#include <QMutex>
#include <QReadWriteLock>
#include <vector>
#include "imageitem.h"

#undef slots
#include <torch/script.h>
#define slots Q_SLOTS

class ModelInference {
public:
    bool loadBundled();

    bool isLoaded() const { return loaded; }
    QString getLastError() const { return lastError; }

    struct Prediction {
        int label = -1;
        float confidence = 0.0f;
        bool success = false;
    };

    Prediction predict(const QImage &image);

    std::vector<PatchResult> predictPatches(const QImage &image, int gridSize = 5);

    QImage extractPatch(const QImage &source, int row, int col, int gridSize);

private:
    torch::Device device = torch::kCPU;
    torch::jit::script::Module model;
    bool loaded = false;
    QString lastError;
    mutable QMutex modelMutex;

    torch::Tensor preprocess(const QImage &src);

    bool loadFromPath(const QString &path);
};

#endif // MODELINFERENCE_H
