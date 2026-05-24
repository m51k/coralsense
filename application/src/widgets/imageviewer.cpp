#include "imageviewer.h"
#include "../colors.h"
#include "../models/imagedataset.h"
#include "labeldialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QPainter>
#include <QKeyEvent>
#include <QImage>

ImageViewer::ImageViewer(ImageDataset &ds, const std::vector<size_t> &datasetIndices,
                         size_t startIndex, int partialThreshold, QWidget *parent)
    : QDialog(parent), dataset(ds), indices(datasetIndices), currentIdx(startIndex),
      partialThreshold(partialThreshold) {
    setWindowTitle("Image Viewer");
    resize(1200, 900);
    setupUI();
    updateView();
}

void ImageViewer::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QHBoxLayout *topBar = new QHBoxLayout();
    filenameLabel = new QLabel();
    filenameLabel->setStyleSheet(AppColors::Styles::titleNormal());
    topBar->addWidget(filenameLabel);

    infoLabel = new QLabel();
    infoLabel->setAlignment(Qt::AlignCenter);
    topBar->addWidget(infoLabel, 1);

    prevBtn = new QPushButton("Previous", this);
    nextBtn = new QPushButton("Next", this);
    editLabelBtn = new QPushButton("Edit Label", this);

    topBar->addWidget(prevBtn);
    topBar->addWidget(nextBtn);
    topBar->addWidget(editLabelBtn);
    mainLayout->addLayout(topBar);

    QHBoxLayout *contentLayout = new QHBoxLayout();
    QScrollArea *imageScroll = new QScrollArea(this);
    imageLabel = new QLabel();
    imageLabel->setAlignment(Qt::AlignCenter);
    imageScroll->setWidget(imageLabel);
    imageScroll->setWidgetResizable(true);
    imageScroll->setMinimumWidth(600);
    contentLayout->addWidget(imageScroll, 2);

    QScrollArea *patchScroll = new QScrollArea(this);
    patchContainer = new QWidget();
    patchGrid = new QGridLayout(patchContainer);
    patchGrid->setSpacing(5);
    patchScroll->setWidget(patchContainer);
    patchScroll->setWidgetResizable(true);
    contentLayout->addWidget(patchScroll, 1);
    mainLayout->addLayout(contentLayout, 1);

    QHBoxLayout *bottomBar = new QHBoxLayout();
    patchToggleBtn = new QPushButton("Hide Patches", this);
    QPushButton *closeBtn = new QPushButton("Close", this);
    bottomBar->addWidget(patchToggleBtn);
    bottomBar->addStretch();
    bottomBar->addWidget(closeBtn);
    mainLayout->addLayout(bottomBar);

    connect(prevBtn, &QPushButton::clicked, this, &ImageViewer::previousImage);
    connect(nextBtn, &QPushButton::clicked, this, &ImageViewer::nextImage);
    connect(patchToggleBtn, &QPushButton::clicked, this, &ImageViewer::togglePatchOverlay);
    connect(editLabelBtn, &QPushButton::clicked, this, &ImageViewer::editLabel);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    setFocusPolicy(Qt::StrongFocus);
}

void ImageViewer::keyPressEvent(QKeyEvent *event) {
    switch (event->key()) {
        case Qt::Key_Left:
        case Qt::Key_PageUp:
            previousImage();
            break;
        case Qt::Key_Right:
        case Qt::Key_PageDown:
        case Qt::Key_Space:
            nextImage();
            break;
        case Qt::Key_Escape:
            accept();
            break;
        default:
            QDialog::keyPressEvent(event);
    }
}

void ImageViewer::previousImage() {
    if (currentIdx > 0) {
        currentIdx--;
        updateView();
    }
}

void ImageViewer::nextImage() {
    if (currentIdx < indices.size() - 1) {
        currentIdx++;
        updateView();
    }
}

void ImageViewer::updateView() {
    if (indices.empty() || currentIdx >= indices.size()) return;

    size_t datasetIndex = indices[currentIdx];

    if (datasetIndex >= dataset.size()) {
        imageLabel->setText("Error: Invalid dataset index");
        return;
    }

    ImageItem &item = dataset[datasetIndex];

    setWindowTitle(QString("Image Viewer (%1/%2): %3")
        .arg(currentIdx + 1)
        .arg(indices.size())
        .arg(item.filename));

    filenameLabel->setText(item.filename);

    QImage fullImage(item.filepath);
    if (fullImage.isNull()) {
        imageLabel->setText("Failed to load image");
        return;
    }

    int squareSrc = qMin(fullImage.width(), fullImage.height());
    int cropX = (fullImage.width() - squareSrc) / 2;
    int cropY = (fullImage.height() - squareSrc) / 2;
    QImage squareImage = fullImage.copy(cropX, cropY, squareSrc, squareSrc);

    int maxSize = 700;
    QPixmap pixmap = QPixmap::fromImage(
        squareImage.scaled(maxSize, maxSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));

    if (showPatches && !item.patches.empty()) {
        QPainter painter(&pixmap);
        painter.setOpacity(0.4);

        double scaleX = (double) pixmap.width() / squareSrc;
        double scaleY = (double) pixmap.height() / squareSrc;

        for (const auto &p: item.patches) {
            QColor color = (p.label == CoralLabels::BLEACHED) ? AppColors::BleachedPatch : AppColors::HealthyPatch;
            painter.setPen(QPen(color, 2));
            painter.setBrush(color);

            QRect scaledRect(
                (p.sourceRect.x() - cropX) * scaleX,
                (p.sourceRect.y() - cropY) * scaleY,
                p.sourceRect.width() * scaleX,
                p.sourceRect.height() * scaleY
            );
            painter.drawRect(scaledRect);

            painter.setOpacity(1.0);
            painter.setPen(AppColors::TextWhite);
            painter.drawText(scaledRect, Qt::AlignCenter,
                             QString::number(int(p.confidence * 100)));
            painter.setOpacity(0.4);
        }
        painter.end();
    }

    imageLabel->setPixmap(pixmap);
    currentPixmap = pixmap;

    QString status;
    if (item.label == -1) {
        status = QString("<span style='%1'>Unlabeled</span>")
                .arg(AppColors::Styles::textMuted());
    } else {
        QString labelText = item.getLabelText(partialThreshold);
        QString source = item.autoLabeled ? "AI" : "Manual";
        QColor color = item.getStatusColor(partialThreshold);
        status = QString("<span style='color:%1; font-weight:bold;'>%2</span> (%3% confidence, %4)")
                .arg(color.name()).arg(labelText).arg(int(item.confidence * 100)).arg(source);
    }
    infoLabel->setText(QString("Image %1 of %2 | %3")
        .arg(currentIdx + 1).arg(indices.size()).arg(status));

    prevBtn->setEnabled(currentIdx > 0);
    nextBtn->setEnabled(currentIdx < indices.size() - 1);

    createPatchGrid();
}

void ImageViewer::createPatchGrid() {
    QLayoutItem *child;
    while ((child = patchGrid->takeAt(0)) != nullptr) {
        if (child->widget()) delete child->widget();
        delete child;
    }

    if (indices.empty() || currentIdx >= indices.size()) return;

    size_t datasetIndex = indices[currentIdx];

    if (datasetIndex >= dataset.size()) return;

    ImageItem &item = dataset[datasetIndex];

    if (item.patches.empty()) {
        QLabel *noPatches = new QLabel("No patch analysis available.\nRun 'Analyse Patches' first.");
        noPatches->setAlignment(Qt::AlignCenter);
        patchGrid->addWidget(noPatches, 0, 0);
        return;
    }

    int bleachedCount = 0;
    float totalConf = 0;
    for (const auto &p: item.patches) {
        if (p.label == CoralLabels::BLEACHED) bleachedCount++;
        totalConf += p.confidence;
    }

    QLabel *summary = new QLabel(QString("Patches: %1 | Bleached: %2 | Avg Conf: %3%")
        .arg(item.patches.size())
        .arg(bleachedCount)
        .arg(int(totalConf / item.patches.size() * 100)));
    summary->setStyleSheet(QString("%1 padding: 5px;").arg(AppColors::Styles::bold));
    patchGrid->addWidget(summary, 0, 0, 1, item.patchGridSize);

    QImage sourceImage(item.filepath);
    if (sourceImage.isNull()) {
        QLabel *errorLabel = new QLabel("Failed to load source image for patches");
        errorLabel->setAlignment(Qt::AlignCenter);
        patchGrid->addWidget(errorLabel, 1, 0);
        return;
    }

    for (const auto &patch: item.patches) {
        QWidget *pw = createPatchWidget(patch, sourceImage);
        patchGrid->addWidget(pw, patch.row + 1, patch.col);
    }
}

QWidget *ImageViewer::createPatchWidget(const PatchResult &patch, const QImage &sourceImage) {
    QWidget *widget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(widget);
    layout->setSpacing(2);
    layout->setContentsMargins(3, 3, 3, 3);

    QRect validRect = patch.sourceRect.intersected(sourceImage.rect());
    if (validRect.isEmpty()) {
        QLabel *errorLabel = new QLabel("Invalid patch");
        layout->addWidget(errorLabel);
        return widget;
    }

    QImage patchImg = sourceImage.copy(validRect);
    QPixmap scaled = QPixmap::fromImage(patchImg.scaled(100, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    QLabel *imgLabel = new QLabel();
    imgLabel->setPixmap(scaled);
    imgLabel->setFixedSize(100, 100);

    QString color = (patch.label == CoralLabels::BLEACHED)
                        ? AppColors::BleachedDark.name()
                        : AppColors::HealthyDark.name();
    QString bg = (patch.label == CoralLabels::BLEACHED) ? AppColors::BleachedBg.name() : AppColors::HealthyBg.name();

    imgLabel->setStyleSheet(QString("border: %1px solid %2;")
        .arg(AppColors::FocusBorderWidth).arg(color));

    QString text = QString("%1\n%2%")
            .arg(patch.label == CoralLabels::BLEACHED ? "BLEACHED" : "HEALTHY")
            .arg(int(patch.confidence * 100));

    QLabel *textLabel = new QLabel(text);
    textLabel->setAlignment(Qt::AlignCenter);
    textLabel->setStyleSheet(
        QString("%1 color: %2;").arg(AppColors::Styles::fontSize(8)).arg(color));

    layout->addWidget(imgLabel, 0, Qt::AlignCenter);
    layout->addWidget(textLabel);

    widget->setStyleSheet(QString("background: %1; border-radius: 4px;").arg(bg));

    return widget;
}

void ImageViewer::togglePatchOverlay() {
    showPatches = !showPatches;
    patchToggleBtn->setText(showPatches ? "Hide Patches" : "Show Patches");
    patchContainer->setVisible(showPatches);
    updateView();
}

void ImageViewer::editLabel() {
    if (indices.empty() || currentIdx >= indices.size()) return;

    size_t datasetIndex = indices[currentIdx];

    if (datasetIndex >= dataset.size()) return;

    ImageItem &item = dataset[datasetIndex];

    LabelDialog dialog(item.label, item.confidence, item.autoLabeled, this);

    if (dialog.exec() == QDialog::Accepted) {
        int newLabel = dialog.selectedLabel();

        item.label = newLabel;
        item.autoLabeled = false;
        item.confidence = (newLabel != -1) ? 1.0f : 0.0f;
        item.patches.clear();
        updateView();
    }
}
