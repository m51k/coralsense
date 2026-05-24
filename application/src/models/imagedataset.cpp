#include "imagedataset.h"
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QImage>

void ImageDataset::clear() {
    images.clear();
    basePath.clear();
}

bool ImageDataset::loadFromFolder(const QString &folder) {
    clear();
    basePath = folder;

    QDir dir(folder);
    QStringList filters;
    filters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.tiff";
    QFileInfoList files = dir.entryInfoList(filters, QDir::Files);

    int fileCount = files.size();
    if (fileCount < 0) return false;

    images.reserve(static_cast<size_t>(fileCount));
    for (const QFileInfo &file: files) {
        ImageItem item;
        item.filepath = file.absoluteFilePath();
        item.filename = file.fileName();

        QImage img(item.filepath);
        if (!img.isNull()) {
            item.thumbnail = QPixmap::fromImage(
                img.scaled(150, 150, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)
            );
        }

        images.push_back(std::move(item));
    }

    return !images.empty();
}

bool ImageDataset::addImage(const QString &filepath) {
    QFileInfo file(filepath);
    if (!file.exists()) return false;

    for (const auto &img: images) {
        if (img.filepath == filepath) return false;
    }

    ImageItem item;
    item.filepath = file.absoluteFilePath();
    item.filename = file.fileName();

    QImage img(item.filepath);
    if (img.isNull()) return false;

    item.thumbnail = QPixmap::fromImage(
        img.scaled(150, 150, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)
    );

    images.push_back(std::move(item));
    return true;
}

void ImageDataset::deleteImage(size_t index) {
    if (index < images.size()) {
        images.erase(images.begin() + index);
    }
}

std::vector<size_t> ImageDataset::getFilteredIndices(int labelFilter, int typeFilter, int bleachedThreshold) const {
    std::vector<size_t> result;

    for (size_t i = 0; i < images.size(); ++i) {
        const auto &item = images[i];
        bool match = true;

        if (labelFilter != -1) {
            if (labelFilter == CoralLabels::BLEACHED) {
                // Bleached filter: bleached patch count meets or exceeds threshold
                if (!item.patches.empty()) {
                    if (!item.isBleachedByPatches(bleachedThreshold)) match = false;
                } else {
                    if (item.label != CoralLabels::BLEACHED) match = false;
                }
            } else if (labelFilter == CoralLabels::HEALTHY) {
                // Healthy filter: not bleached-by-patches (or stored label is healthy for patch-less images)
                if (!item.patches.empty()) {
                    if (item.isBleachedByPatches(bleachedThreshold)) match = false;
                } else {
                    if (item.label != CoralLabels::HEALTHY) match = false;
                }
            }
        }

        if (typeFilter != -1 && match) {
            if (typeFilter == 2) {
                if (item.label != -1) match = false;
            } else if (typeFilter == 0) {
                if (item.label == -1 || item.autoLabeled) match = false;
            } else if (typeFilter == 1) {
                if (!item.autoLabeled) match = false;
            }
        }

        if (match) result.push_back(i);
    }

    return result;
}

QPixmap ImageDataset::getThumbnail(size_t index, int /*size*/) {
    if (index >= images.size()) return QPixmap();
    return images[index].thumbnail;
}

ImageDataset::Stats ImageDataset::getStats() const {
    Stats s;
    s.total = static_cast<int>(images.size());
    for (const auto &img: images) {
        if (img.label != -1) {
            s.labeled++;
            if (img.autoLabeled) s.autoLabeled++;
            else s.manual++;
        }
    }
    return s;
}

bool ImageDataset::saveLabels(const QString &csvPath) const {
    QFile file(csvPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    QTextStream out(&file);
    out << "filename,label,confidence,auto_labeled\n";
    for (const auto &item: images) {
        out << item.filename << ","
                << item.label << ","
                << item.confidence << ","
                << (item.autoLabeled ? "1" : "0") << "\n";
    }
    return true;
}

bool ImageDataset::loadLabels(const QString &csvPath) {
    QFile file(csvPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return false;

    QTextStream in(&file);
    in.readLine();

    QMap<QString, std::tuple<int, float, bool> > labelMap;
    while (!in.atEnd()) {
        QStringList parts = in.readLine().split(',');
        if (parts.size() >= 4) {
            labelMap[parts[0]] = std::make_tuple(
                parts[1].toInt(),
                parts[2].toFloat(),
                parts[3] == "1"
            );
        }
    }

    for (auto &item: images) {
        if (labelMap.contains(item.filename)) {
            auto [lbl, conf, autoLbl] = labelMap[item.filename];
            item.label = lbl;
            item.confidence = conf;
            item.autoLabeled = autoLbl;
        }
    }
    return true;
}

ImageDataset::PatchStats ImageDataset::savePatches(const QString &csvPath) const {
    PatchStats stats;

    QFile file(csvPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        stats.errors << QString("Cannot open for writing: %1").arg(csvPath);
        return stats;
    }

    QTextStream out(&file);
    out << "filename,row,col,label,confidence,rect_x,rect_y,rect_w,rect_h\n";

    for (const auto &item: images) {
        if (item.patches.empty()) continue;

        ++stats.imageCount;
        for (const auto &p: item.patches) {
            out << item.filename << ","
                    << p.row << ","
                    << p.col << ","
                    << p.label << ","
                    << p.confidence << ","
                    << p.sourceRect.x() << ","
                    << p.sourceRect.y() << ","
                    << p.sourceRect.width() << ","
                    << p.sourceRect.height() << "\n";
            ++stats.patchCount;
        }
    }

    return stats;
}

ImageDataset::PatchStats ImageDataset::loadPatches(const QString &csvPath) {
    PatchStats stats;

    QFile file(csvPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        stats.errors << QString("Cannot open for reading: %1").arg(csvPath);
        return stats;
    }

    QMap<QString, size_t> indexMap;
    for (size_t i = 0; i < images.size(); ++i)
        indexMap[images[i].filename] = i;

    QTextStream in(&file);
    in.readLine();

    QMap<size_t, std::vector<PatchResult> > patchMap;

    int lineNumber = 1;
    while (!in.atEnd()) {
        ++lineNumber;
        QStringList parts = in.readLine().split(',');

        if (parts.size() < 9) {
            ++stats.skipped;
            stats.errors << QString("Line %1: expected 9 fields, got %2")
                    .arg(lineNumber).arg(parts.size());
            continue;
        }

        const QString &filename = parts[0];
        if (!indexMap.contains(filename)) {
            ++stats.skipped;
            static QSet<QString> reported;
            if (!reported.contains(filename)) {
                stats.errors << QString("Unknown filename (line %1): %2")
                        .arg(lineNumber).arg(filename);
                reported.insert(filename);
            }
            continue;
        }

        bool ok = true;
        PatchResult p;
        p.row = parts[1].toInt(&ok);
        if (!ok) goto parseError;
        p.col = parts[2].toInt(&ok);
        if (!ok) goto parseError;
        p.label = parts[3].toInt(&ok);
        if (!ok) goto parseError;
        p.confidence = parts[4].toFloat(&ok);
        if (!ok) goto parseError;
        {
            int rx = parts[5].toInt(&ok);
            if (!ok) goto parseError;
            int ry = parts[6].toInt(&ok);
            if (!ok) goto parseError;
            int rw = parts[7].toInt(&ok);
            if (!ok) goto parseError;
            int rh = parts[8].toInt(&ok);
            if (!ok) goto parseError;
            p.sourceRect = QRect(rx, ry, rw, rh);
        }

        patchMap[indexMap[filename]].push_back(p);
        ++stats.patchCount;
        continue;

    parseError:
        ++stats.skipped;
        stats.errors << QString("Line %1: parse error in numeric field").arg(lineNumber);
    }

    for (auto it = patchMap.begin(); it != patchMap.end(); ++it) {
        size_t idx = it.key();
        images[idx].patches = std::move(it.value());

        if (images[idx].autoLabeled || images[idx].label == -1)
            images[idx].computeOverallFromPatches();

        ++stats.imageCount;
    }

    return stats;
}

ImageDataset::RenameResult ImageDataset::renameFilesByLabel(int bleachedThreshold) {
    RenameResult result;

    for (auto &item: images) {
        if (item.label == -1) {
            result.skipped++;
            continue;
        }

        bool isBleached = item.isBleachedByPatches(bleachedThreshold);
        QString prefix = isBleached ? "Bleached" : "Healthy";

        QString newName = generateUniqueName(item, prefix);
        QString newPath = basePath + "/" + newName;

        if (QFile::rename(item.filepath, newPath)) {
            item.filepath = newPath;
            item.filename = newName;
            result.renamed++;
        } else {
            result.skipped++;
            result.errors << QString("Failed to rename: %1").arg(item.filename);
        }
    }
    return result;
}

bool ImageDataset::isFullyLabeled() const {
    for (const auto &img: images) {
        if (img.label == -1) return false;
    }
    return !images.empty();
}

QString ImageDataset::generateUniqueName(const ImageItem &item, const QString &prefix) {
    QString newName = prefix + "_" + item.filename;
    QString newPath = basePath + "/" + newName;

    if (!QFile::exists(newPath) || newPath == item.filepath)
        return newName;

    int counter = 1;
    QString base = item.filename;
    int dotIndex = base.lastIndexOf('.');
    QString ext = (dotIndex > 0) ? base.mid(dotIndex) : "";
    QString name = (dotIndex > 0) ? base.left(dotIndex) : base;

    do {
        newName = QString("%1_%2_%3%4").arg(prefix).arg(name).arg(counter).arg(ext);
        newPath = basePath + "/" + newName;
        counter++;
    } while (QFile::exists(newPath) && newPath != item.filepath);

    return newName;
}
