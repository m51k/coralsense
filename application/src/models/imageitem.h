#ifndef IMAGEITEM_H
#define IMAGEITEM_H

#include <QString>
#include <QPixmap>
#include <QColor>
#include "../colors.h"
#include <vector>

namespace CoralLabels {
    constexpr int HEALTHY = 1;
    constexpr int BLEACHED = 0;
}

struct PatchResult {
    int label = -1;
    float confidence = 0.0f;
    int row = 0;
    int col = 0;
    QRect sourceRect;
};

struct ImageItem {
    QString filepath;
    QString filename;
    QPixmap thumbnail;
    QPixmap fullImage;
    int label = -1;
    float confidence = 0.0f;
    bool autoLabeled = false;

    std::vector<PatchResult> patches;
    int patchGridSize = 5;
    int patchSize = 224;

    QString getLabelText(int threshold = 1) const {
        if (label == -1) return "Pending";
        if (isBleachedByPatches(threshold)) return "Bleached";
        if (!patches.empty()) return "Healthy";
        return label == CoralLabels::HEALTHY ? "Healthy" : "Bleached";
    }

    QString getStatusText(int threshold = 1) const {
        if (label == -1) return "Pending";
        QString src = autoLabeled ? "auto" : "manual";
        QString text = QString("%1\n%2% (%3)").arg(getLabelText(threshold)).arg(int(confidence * 100)).arg(src);
        if (!patches.empty())
            text += QString("\n%1/%2 patches bleached").arg(bleachedPatchCount()).arg(patches.size());
        return text;
    }

    QColor getStatusColor(int threshold = 1) const {
        if (label == -1) return AppColors::Pending;
        if (isBleachedByPatches(threshold)) return AppColors::Bleached;
        if (!patches.empty()) return AppColors::Healthy;
        return label == CoralLabels::HEALTHY ? AppColors::Healthy : AppColors::Bleached;
    }

    QString getBackgroundColor(int threshold = 1) const {
        if (label == -1) return AppColors::UnlabeledBg.name();
        if (isBleachedByPatches(threshold)) return AppColors::BleachedBg.name();
        if (!patches.empty()) return AppColors::HealthyBg.name();
        return label == CoralLabels::HEALTHY ? AppColors::HealthyBg.name() : AppColors::BleachedBg.name();
    }

    int healthyPatchCount() const {
        int n = 0;
        for (const auto &p: patches)
            if (p.label == CoralLabels::HEALTHY) n++;
        return n;
    }

    // Classification logic:
    //   bleachedCount >= threshold  -> Bleached
    //   otherwise                  -> Healthy
    bool isBleachedByPatches(int threshold) const {
        if (patches.empty()) return false;
        return bleachedPatchCount() >= threshold;
    }

    int bleachedPatchCount() const {
        int n = 0;
        for (const auto &p: patches)
            if (p.label == CoralLabels::BLEACHED) n++;
        return n;
    }

    void computeOverallFromPatches() {
        if (patches.empty()) return;

        int total = static_cast<int>(patches.size());
        int bleached = 0;
        int healthy = 0;

        for (const auto &p: patches) {
            if (p.label == CoralLabels::BLEACHED) bleached++;
            else if (p.label == CoralLabels::HEALTHY) healthy++;
        }

        if (total == 0) return;

        if (bleached >= healthy) {
            label = CoralLabels::BLEACHED;
            confidence = static_cast<float>(bleached) / total;
        } else {
            label = CoralLabels::HEALTHY;
            confidence = static_cast<float>(healthy) / total;
        }

        autoLabeled = true;
    }
};

#endif // IMAGEITEM_H
