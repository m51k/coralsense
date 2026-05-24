#include "patchview.h"
#include "../colors.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QImage>
#include <QScrollArea>
#include <QPushButton>

PatchView::PatchView(const ImageItem &item, int partialThreshold, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(QString("Patch Analysis: %1").arg(item.filename));
    resize(800, 900);
    setupUI(item, partialThreshold);
}

void PatchView::setupUI(const ImageItem &item, int partialThreshold) {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *overallLabel = new QLabel();
    overallLabel->setAlignment(Qt::AlignCenter);

    QString overallText;
    QColor bgColor;
    QString textColorName;

    if (item.isBleachedByPatches(partialThreshold)) {
        overallText = QString("OVERALL: BLEACHED (%1/%2 patches bleached)")
                .arg(item.bleachedPatchCount()).arg(item.patches.size());
        bgColor = AppColors::BleachedLight;
        textColorName = AppColors::BleachedDark.name();
    } else {
        overallText = QString("OVERALL: HEALTHY (%1/%2 patches bleached)")
                .arg(item.bleachedPatchCount()).arg(item.patches.size());
        bgColor = AppColors::HealthyLight;
        textColorName = AppColors::HealthyDark.name();
    }
    overallLabel->setText(overallText);

    overallLabel->setStyleSheet(
        QString("%1 %2 color: %3; padding: 15px; background: %4; border-radius: 8px;")
        .arg(AppColors::Styles::fontSize(16))
        .arg(AppColors::Styles::bold)
        .arg(textColorName)
        .arg(bgColor.name())
    );

    mainLayout->addWidget(overallLabel);

    int total = item.patches.size();
    int bleached = 0;
    for (const auto &p: item.patches) {
        if (p.label == CoralLabels::BLEACHED) bleached++;
    }

    QLabel *statsLabel = new QLabel(
        QString("Patches analyzed: %1 | Bleached: %2 | Healthy patches: %3")
        .arg(total).arg(bleached).arg(total - bleached)
    );
    statsLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(statsLabel);

    QScrollArea *scrollArea = new QScrollArea(this);
    QWidget *container = new QWidget();
    QGridLayout *patchGrid = new QGridLayout(container);
    patchGrid->setSpacing(5);

    QImage sourceImage(item.filepath);

    for (const auto &patch: item.patches) {
        QWidget *pw = createPatchWidget(patch, sourceImage);
        patchGrid->addWidget(pw, patch.row, patch.col);
    }

    scrollArea->setWidget(container);
    scrollArea->setWidgetResizable(true);
    mainLayout->addWidget(scrollArea);

    QPushButton *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    mainLayout->addWidget(closeBtn, 0, Qt::AlignCenter);
}

QWidget *PatchView::createPatchWidget(const PatchResult &patch, const QImage &sourceImage) {
    QWidget *widget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(widget);
    layout->setSpacing(2);
    layout->setContentsMargins(3, 3, 3, 3);

    QImage patchImg = sourceImage.copy(patch.sourceRect);
    QPixmap scaled = QPixmap::fromImage(patchImg.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    QLabel *imgLabel = new QLabel();
    imgLabel->setPixmap(scaled);
    imgLabel->setFixedSize(120, 120);

    QString borderColor = (patch.label == CoralLabels::BLEACHED)
                              ? AppColors::BleachedDark.name()
                              : AppColors::HealthyDark.name();

    imgLabel->setStyleSheet(QString("border: %1px solid %2;")
        .arg(AppColors::FocusBorderWidth)
        .arg(borderColor));

    QString text = QString("%1\n%2%")
            .arg(patch.label == CoralLabels::BLEACHED ? "BLEACHED" : "HEALTHY")
            .arg(int(patch.confidence * 100));

    QLabel *textLabel = new QLabel(text);
    textLabel->setAlignment(Qt::AlignCenter);
    textLabel->setStyleSheet(
        QString("%1 %2 color: %3;")
        .arg(AppColors::Styles::fontSize(9))
        .arg(AppColors::Styles::bold)
        .arg(borderColor)
    );

    layout->addWidget(imgLabel, 0, Qt::AlignCenter);
    layout->addWidget(textLabel);

    QString bgColor = (patch.label == CoralLabels::BLEACHED)
                          ? AppColors::BleachedBg.name()
                          : AppColors::HealthyBg.name();

    widget->setStyleSheet(
        QString("background: %1; border-radius: 4px;").arg(bgColor)
    );

    return widget;
}
