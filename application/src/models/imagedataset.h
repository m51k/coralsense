#ifndef IMAGEDATASET_H
#define IMAGEDATASET_H

#include "imageitem.h"
#include <vector>
#include <QString>
#include <QMap>
#include <functional>

class ImageDataset {
public:
    struct Stats {
        int total = 0;
        int labeled = 0;
        int autoLabeled = 0;
        int manual = 0;
        int unlabeled() const { return total - labeled; }
    };

    struct RenameResult {
        int renamed = 0;
        int skipped = 0;
        QStringList errors;
    };

    struct PatchStats {
        int imageCount = 0;
        int patchCount = 0;
        int skipped = 0;
        QStringList errors;
    };

    void clear();

    bool loadFromFolder(const QString &folder);

    bool addImage(const QString &filepath);

    void deleteImage(size_t index);

    size_t size() const { return images.size(); }
    bool empty() const { return images.empty(); }
    QString getBasePath() const { return basePath; }

    ImageItem &operator[](size_t index) { return images[index]; }
    const ImageItem &operator[](size_t index) const { return images[index]; }

    QPixmap getThumbnail(size_t index, int size);

    Stats getStats() const;

    bool saveLabels(const QString &csvPath) const;

    bool loadLabels(const QString &csvPath);

    PatchStats savePatches(const QString &csvPath) const;

    PatchStats loadPatches(const QString &csvPath);

    RenameResult renameFilesByLabel(int bleachedThreshold);

    bool isFullyLabeled() const;

    std::vector<size_t> getFilteredIndices(
        int labelFilter, // -1=All, 0=Healthy, 1=Bleached
        int typeFilter, // -1=All, 0=Manual, 1=Auto, 2=Unlabeled
        int bleachedThreshold = 1 // Min bleached patches to count as "bleached"
    ) const;

private:
    std::vector<ImageItem> images;
    QString basePath;

    QString generateUniqueName(const ImageItem &item, const QString &prefix);
};

#endif // IMAGEDATASET_H
