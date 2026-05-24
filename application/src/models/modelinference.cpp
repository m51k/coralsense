#include "modelinference.h"
#include <QCoreApplication>
#include <QDir>
#include <QPainter>
#include <QMutexLocker>

namespace {
    int mapModelOutput(int rawOutput) {
        return rawOutput == 0 ? CoralLabels::BLEACHED : CoralLabels::HEALTHY;
    }
}

bool ModelInference::loadFromPath(const QString &path) {
    QMutexLocker locker(&modelMutex);
    try {
        model = torch::jit::load(path.toStdString(), device);
        model.eval();
        loaded = true;
        return true;
    } catch (const c10::Error &e) {
        loaded = false;
        lastError = QString::fromStdString(e.what());
        return false;
    }
}

bool ModelInference::loadBundled() {
    QStringList possiblePaths;
    possiblePaths << QCoreApplication::applicationDirPath() + "/coral_model.pt";
    possiblePaths << QCoreApplication::applicationDirPath() + "/../../models/coral_model.pt";

    for (const QString &path: possiblePaths) {
        if (QFile::exists(path)) {
            if (loadFromPath(path)) {
                return true;
            }
        }
    }

    lastError = "Bundled model not found. Searched:\n" + possiblePaths.join("\n");
    return false;
}

ModelInference::Prediction ModelInference::predict(const QImage &image) {
    if (!loaded || image.isNull()) return Prediction{};

    QMutexLocker locker(&modelMutex);
    try {
        auto input = preprocess(image);
        auto output = model.forward({input}).toTensor();

        auto rawPred = output.argmax(1).item<int>();
        auto conf = torch::softmax(output, 1).max().item<float>();

        return Prediction{mapModelOutput(rawPred), conf, true};
    } catch (const std::exception &e) {
        lastError = e.what();
        return Prediction{};
    }
}

QImage ModelInference::extractPatch(const QImage &source, int row, int col, int gridSize) {
    if (gridSize <= 0) return QImage();

    int w = source.width();
    int h = source.height();

    int squareSize = qMin(w, h);
    int step = squareSize / gridSize;
    int offsetX = (w - squareSize) / 2;
    int offsetY = (h - squareSize) / 2;

    int x = offsetX + col * step;
    int y = offsetY + row * step;
    int patchWidth = qMin(step, w - x);
    int patchHeight = qMin(step, h - y);

    if (patchWidth <= 0 || patchHeight <= 0 || x < 0 || y < 0) return QImage();

    QImage patch = source.copy(QRect(x, y, patchWidth, patchHeight));
    return patch.scaled(224, 224, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

std::vector<PatchResult> ModelInference::predictPatches(const QImage &image, int gridSize) {
    std::vector<PatchResult> results;

    if (!loaded || image.isNull() || gridSize <= 0) return results;

    int w = image.width(), h = image.height();
    int squareSize = qMin(w, h);
    int step = squareSize / gridSize;
    int offsetX = (w - squareSize) / 2;
    int offsetY = (h - squareSize) / 2;

    QMutexLocker locker(&modelMutex);
    try {
        for (int row = 0; row < gridSize; ++row) {
            for (int col = 0; col < gridSize; ++col) {
                QImage patch = extractPatch(image, row, col, gridSize);
                if (patch.isNull()) {
                    results.clear();
                    return results;
                }

                auto input = preprocess(patch);
                auto output = model.forward({input}).toTensor();
                auto probs = torch::softmax(output, 1);

                int patchX = offsetX + col * step;
                int patchY = offsetY + row * step;

                PatchResult r;
                r.row = row;
                r.col = col;
                r.label = mapModelOutput(output.argmax(1).item<int>());
                r.confidence = std::get<0>(probs.max(1)).item<float>();
                r.sourceRect = QRect(patchX, patchY,
                                     qMin(step, w - patchX),
                                     qMin(step, h - patchY));
                results.push_back(r);
            }
        }
    } catch (const std::exception &e) {
        lastError = e.what();
        results.clear();
    }

    return results;
}

torch::Tensor ModelInference::preprocess(const QImage &src) {
    QImage rgb = src.scaled(224, 224, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            .convertToFormat(QImage::Format_RGB888);

    return torch::from_blob(rgb.bits(), {224, 224, 3}, torch::kByte).clone().to(device);
}
