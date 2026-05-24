#include "mainwindow.h"
#include "widgets/imagecard.h"
#include "widgets/labeldialog.h"
#include "widgets/patchview.h"
#include "widgets/imageviewer.h"
#include "colors.h"
#include <QApplication>
#include <QWidget>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <QGridLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QProgressDialog>
#include <QComboBox>
#include <QSpinBox>
#include <QTimer>
#include <QDir>
#include <QToolButton>
#include <QToolBar>
#include <QMenu>
#include <QElapsedTimer>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUI();

    if (!inference.loadBundled()) {
        lblStatus->setStyleSheet(AppColors::Styles::textMuted());
        lblStatus->setText("No AI model found - manual labeling only");
    } else {
        updateStatus();
    }
}

MainWindow::~MainWindow() {
    for (QPointer<QDialog> &viewer: openViewers) {
        if (viewer) {
            viewer->close();
            viewer->deleteLater();
        }
    }
}

void MainWindow::selectFolder() {
    QString folder = QFileDialog::getExistingDirectory(this, "Select Image Folder");
    if (folder.isEmpty()) return;

    // Load all valid images from selected folder
    if (dataset.loadFromFolder(folder)) {
        selectedDisplayIndices.clear();

        // Block signals while resetting controls
        {
            QSignalBlocker b1(comboLabelFilter), b2(comboTypeFilter), b3(spinBleachedThreshold);
            comboLabelFilter->setCurrentIndex(0);
            comboTypeFilter->setCurrentIndex(0);
            spinBleachedThreshold->setValue(1);
        }

        currentLabelFilter = -1;
        currentTypeFilter = -1;
        currentBleachedThreshold = 1;

        comboLabelFilter->setEnabled(true);
        comboTypeFilter->setEnabled(true);
        spinBleachedThreshold->setEnabled(true);

        QDir dir(folder);

        QString csvPath = dir.filePath("labels.csv");
        bool labelsLoaded = false;
        if (QFile::exists(csvPath)) {
            labelsLoaded = dataset.loadLabels(csvPath);
        }

        QString patchCsvPath = dir.filePath("patches.csv");
        bool patchesLoaded = false;
        if (QFile::exists(patchCsvPath)) {
            auto patchStats = dataset.loadPatches(patchCsvPath);
            patchesLoaded = patchStats.imageCount > 0;
        }

        refreshGrid();
        updateStatus();

        if (labelsLoaded || patchesLoaded) {
            QString msg = "Previous labeling session restored.";
            if (patchesLoaded)
                msg += "\nPatch analysis results loaded.";
            QMessageBox::information(this, "Session Restored", msg);
        }
    } else {
        QMessageBox::warning(this, "No Images", "No valid images found in selected folder");
    }
}

void MainWindow::startLabeling() {
    if (dataset.empty() || !inference.isLoaded()) {
        if (!inference.isLoaded()) {
            QMessageBox::warning(this, "No Model",
                                 "AI model not loaded. Only manual labeling available.");
        }
        return;
    }

    std::vector<size_t> indicesToProcess;

    if (!selectedDisplayIndices.empty()) {
        for (int dispIdx : selectedDisplayIndices) {
            if (dispIdx >= 0 && dispIdx < static_cast<int>(displayedIndices.size())) {
                size_t actualIdx = displayedIndices[dispIdx];
                auto& item = dataset[actualIdx];
                if (item.label == -1 || item.autoLabeled) {
                    indicesToProcess.push_back(actualIdx);
                }
            }
        }
    } else {
        for (size_t i = 0; i < dataset.size(); ++i) {
            if (dataset[i].label == -1 || dataset[i].autoLabeled) {
                indicesToProcess.push_back(i);
            }
        }
    }

    if (indicesToProcess.empty()) {
        QString msg = selectedDisplayIndices.empty()
            ? "All images are already manually labeled."
            : "Selected images are already manually labeled.";
        QMessageBox::information(this, "Nothing to Label", msg);
        return;
    }

    QString modeText = selectedDisplayIndices.empty() ? "all images" : "selected images";
    QProgressDialog progress(QString("Analyzing coral patches (%1)...").arg(modeText),
                             "Cancel", 0, static_cast<int>(indicesToProcess.size()), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(500);

    QElapsedTimer timer;
    timer.start();

    int processed = 0;
    int bleachedCount = 0;

    for (size_t idx : indicesToProcess) {
        progress.setValue(processed);
        if (progress.wasCanceled()) break;

        auto& item = dataset[idx];

        QImage img(item.filepath);
        if (img.isNull()) continue;

        item.fullImage = QPixmap::fromImage(img);
        item.patches = inference.predictPatches(img, item.patchGridSize);
        item.computeOverallFromPatches();

        if (item.label == CoralLabels::BLEACHED) bleachedCount++;

        processed++;
    }

    progress.setValue(static_cast<int>(indicesToProcess.size()));

    qint64 elapsedMs = timer.elapsed();
    double seconds = elapsedMs / 1000.0;

    selectedDisplayIndices.clear();
    refreshGrid();
    updateStatus();

    QMessageBox::information(this, "Analysis Complete",
                             QString("Processed %1 %2 using patch analysis.\n"
                                     "%3 images show signs of bleaching.\n\n"
                                     "Time taken: %4 seconds")
                             .arg(processed)
                             .arg(selectedDisplayIndices.empty() ? "images" : "selected images")
                             .arg(bleachedCount)
                             .arg(seconds, 0, 'f', 2));  // 2 decimal places
    }

void MainWindow::renameFiles() {
    if (dataset.empty()) return;

    auto result = dataset.renameFilesByLabel(currentBleachedThreshold);
    refreshGrid();

    QString msg = QString("Renamed: %1\nSkipped: %2").arg(result.renamed).arg(result.skipped);
    if (!result.errors.isEmpty()) {
        msg += "\n\nErrors:\n" + result.errors.join("\n");
    }

    QMessageBox::information(this, "Rename Complete", msg);
}

void MainWindow::saveLabels() {
    if (dataset.getBasePath().isEmpty()) return;

    QDir dir(dataset.getBasePath());
    QString path = dir.filePath("labels.csv");

    if (dataset.saveLabels(path)) {
        dataset.savePatches(dir.filePath("patches.csv"));

        QString currentText = lblStatus->text();
        lblStatus->setStyleSheet(AppColors::Styles::textSuccess());
        lblStatus->setText(currentText + " [Saved]");
    }
}

void MainWindow::addImages() {
    QStringList files = QFileDialog::getOpenFileNames(this,
                                                      "Select Images to Add",
                                                      dataset.getBasePath().isEmpty()
                                                          ? QDir::homePath()
                                                          : dataset.getBasePath(),
                                                      "Images (*.jpg *.jpeg *.png *.bmp *.tiff)");

    if (files.isEmpty()) return;

    int added = 0;
    for (const QString &file: files) {
        if (dataset.addImage(file)) {
            added++;
        }
    }

    if (added > 0) {
        // Clear selections because indices may change upon adding images
        selectedDisplayIndices.clear();
        refreshGrid();
        updateStatus();
        QMessageBox::information(this, "Images Added",
                                 QString("Added %1 image(s)").arg(added));
    }
}

// Left click handler
void MainWindow::onCardClicked(int displayIndex) {
    auto it = selectedDisplayIndices.find(displayIndex);
    if (it != selectedDisplayIndices.end()) {
        selectedDisplayIndices.erase(it);
    } else {
        selectedDisplayIndices.insert(displayIndex);
    }

    if (displayIndex >= 0 && displayIndex < static_cast<int>(currentCards.size())) {
        currentCards[displayIndex]->setSelected(selectedDisplayIndices.contains(displayIndex));
    }

    updateStatus();
}

// Right click handler
void MainWindow::onCardRightClicked(int displayIndex) {
    // If right click position is invalid, exit, prevents crash
    if (displayIndex < 0 || displayIndex >= static_cast<int>(displayedIndices.size())) return;

    if (!selectedDisplayIndices.contains(displayIndex)) {
        selectedDisplayIndices.clear();
        selectedDisplayIndices.insert(displayIndex);
        for (int i = 0; i < static_cast<int>(currentCards.size()); ++i)
            currentCards[i]->setSelected(selectedDisplayIndices.contains(i));
    }

    size_t seedIndex = displayedIndices[displayIndex];
    openLabelDialog(static_cast<int>(seedIndex));
}

// Double click handler
void MainWindow::onCardDoubleClicked(int displayIndex) {
    // If double click position is invalid, return, prevents crash
    if (displayIndex < 0 || displayIndex >= static_cast<int>(displayedIndices.size())) return;

    ImageViewer *viewer = new ImageViewer(dataset, displayedIndices, displayIndex, currentBleachedThreshold, this);
    viewer->setAttribute(Qt::WA_DeleteOnClose);
    // Track this so that destructor can close it if main window closes first
    openViewers.append(viewer);

    connect(viewer, &QObject::destroyed, this, [this]() {
        openViewers.removeAll(nullptr);
    });

    // Block main window until closed
    viewer->exec();

    // Refresh UI after dialog closes, since labels can be edited here
    // QTimer ensures that the ImageViewer is fully destroyed before refreshing UI
    // https://forum.qt.io/post/164318
    QTimer::singleShot(0, this, [this]() {
        refreshGrid();
        updateStatus();
    });
}

void MainWindow::deleteCurrentImage() {
    if (selectedDisplayIndices.empty()) {
        QMessageBox::information(this, "No Selection", "Click images to select them first, then click Delete");
        return;
    }

    int count = selectedDisplayIndices.size();
    auto reply = QMessageBox::question(this, "Confirm Delete",
                                       QString(
                                           "Remove %1 selected image(s) from the dataset?\n(Files will NOT be deleted from disk)")
                                       .arg(count),
                                       QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) return;

    std::vector<size_t> toDelete;
    for (int dispIdx: selectedDisplayIndices) {
        if (dispIdx >= 0 && dispIdx < static_cast<int>(displayedIndices.size())) {
            toDelete.push_back(displayedIndices[dispIdx]);
        }
    }

    std::sort(toDelete.begin(), toDelete.end(), std::greater<size_t>());

    for (size_t idx: toDelete) {
        dataset.deleteImage(idx);
    }

    selectedDisplayIndices.clear();
    refreshGrid();
    updateStatus();
}

void MainWindow::clearLabels() {
    if (dataset.empty()) return;

    bool hasSelection = !selectedDisplayIndices.empty();

    std::vector<size_t> targets;
    if (hasSelection) {
        for (int dispIdx: selectedDisplayIndices) {
            if (dispIdx >= 0 && dispIdx < static_cast<int>(displayedIndices.size()))
                targets.push_back(displayedIndices[dispIdx]);
        }
    } else {
        for (size_t i = 0; i < dataset.size(); ++i)
            targets.push_back(i);
    }

    if (targets.empty()) return;

    QString question = hasSelection
                           ? QString("Clear labels and patch data for %1 selected image(s)?").arg(targets.size())
                           : QString("Clear labels and patch data for ALL %1 images?").arg(targets.size());

    auto reply = QMessageBox::question(this, "Confirm Clear Labels", question,
                                       QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    for (size_t idx: targets) {
        ImageItem &item = dataset[idx];
        item.label = -1;
        item.confidence = 0.0f;
        item.autoLabeled = false;
        item.patches.clear();
    }

    selectedDisplayIndices.clear();
    refreshGrid();
    updateStatus();
}

void MainWindow::onFilterChanged() {
    currentLabelFilter = comboLabelFilter->currentData().toInt();
    currentTypeFilter = comboTypeFilter->currentData().toInt();
    currentBleachedThreshold = spinBleachedThreshold->value();
    selectedDisplayIndices.clear();
    refreshGrid();
    updateStatus();
}

void MainWindow::setupUI() {
    setWindowTitle("CoralSense - Coral Health Labeller");
    resize(1200, 800);

    // Toolbar
    mainToolBar = addToolBar("Main");
    mainToolBar->setMovable(false);
    mainToolBar->setFloatable(false);
    mainToolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    // File Menu
    auto *fileMenu = new QMenu(this);
    actOpenFolder = fileMenu->addAction("Open Folder", this, &MainWindow::selectFolder);
    actAddImages = fileMenu->addAction("Add Images", this, &MainWindow::addImages);
    fileMenu->addSeparator();
    actSaveLabels = fileMenu->addAction("Save", this, &MainWindow::saveLabels);
    fileMenu->addSeparator();
    actRename = fileMenu->addAction("Rename Files", this, &MainWindow::renameFiles);

    // ToolButton dropdown menu for File
    auto *fileBtn = new QToolButton(this);
    fileBtn->setText("File");
    fileBtn->setMenu(fileMenu);
    fileBtn->setPopupMode(QToolButton::InstantPopup);
    mainToolBar->addWidget(fileBtn);

    mainToolBar->addSeparator();

    // Edit Menu
    auto *editMenu = new QMenu(this);
    actDeleteImage = editMenu->addAction("Delete Selected", this, &MainWindow::deleteCurrentImage);
    editMenu->addSeparator();
    actClearLabels = editMenu->addAction("Clear Labels", this, &MainWindow::clearLabels);

    // ToolButton dropdown menu for Edit
    auto *editBtn = new QToolButton(this);
    editBtn->setText("Edit");
    editBtn->setMenu(editMenu);
    editBtn->setPopupMode(QToolButton::InstantPopup);
    mainToolBar->addWidget(editBtn);

    // Push rest of the items to the right
    auto *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    mainToolBar->addWidget(spacer);

    lblStatus = new QLabel("Loading model...", this);
    lblStatus->setContentsMargins(0, 0, 8, 0);
    lblStatus->setStyleSheet(AppColors::Styles::textMuted());
    mainToolBar->addWidget(lblStatus);

    // Disabled until folder loaded
    actAddImages->setEnabled(false);
    actSaveLabels->setEnabled(false);
    actRename->setEnabled(false);
    actDeleteImage->setEnabled(false);
    actClearLabels->setEnabled(false);

    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    QHBoxLayout *controlLayout = new QHBoxLayout();

    btnStartLabeling = new QPushButton("Analyse Patches", this);
    btnStartLabeling->setEnabled(false);
    controlLayout->addWidget(btnStartLabeling);

    controlLayout->addWidget(new QLabel("Filter:"));

    comboLabelFilter = new QComboBox(this);
    comboLabelFilter->addItem("All Labels", -1);
    comboLabelFilter->addItem("Healthy", CoralLabels::HEALTHY);
    comboLabelFilter->addItem("Bleached", CoralLabels::BLEACHED);

    comboTypeFilter = new QComboBox(this);
    comboTypeFilter->addItem("All Types", -1);
    comboTypeFilter->addItem("Manual", 0);
    comboTypeFilter->addItem("Auto", 1);
    comboTypeFilter->addItem("Unlabeled", 2);

    spinBleachedThreshold = new QSpinBox(this);
    spinBleachedThreshold->setMinimum(1);
    spinBleachedThreshold->setMaximum(25);
    spinBleachedThreshold->setValue(1);
    spinBleachedThreshold->setPrefix("bleached threshold: ");
    spinBleachedThreshold->setToolTip(
        "Minimum number of bleached patches to classify an image as Bleached.\n"
        "1  = most sensitive: any single bleached patch classifies as Bleached.\n"
        "25 = least sensitive: all 25 patches must be bleached to classify as Bleached.");

    controlLayout->addWidget(comboLabelFilter);
    controlLayout->addWidget(comboTypeFilter);
    controlLayout->addWidget(spinBleachedThreshold);
    controlLayout->addStretch();

    comboLabelFilter->setEnabled(false);
    comboTypeFilter->setEnabled(false);
    spinBleachedThreshold->setEnabled(false);

    auto *hintLabel = new QLabel("Click = Select  |  Right-click = Edit Label  |  Double-click = Full View");
    hintLabel->setStyleSheet(AppColors::Styles::hintText());
    controlLayout->addWidget(hintLabel);

    mainLayout->addLayout(controlLayout);

    scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);

    gridWidget = new QWidget();
    gridLayout = new QGridLayout(gridWidget);
    gridLayout->setSpacing(10);
    gridLayout->setContentsMargins(10, 10, 10, 10);

    scrollArea->setWidget(gridWidget);
    mainLayout->addWidget(scrollArea);

    connect(btnStartLabeling, &QPushButton::clicked, this, &MainWindow::startLabeling);

    connect(comboLabelFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onFilterChanged);
    connect(comboTypeFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onFilterChanged);
    connect(spinBleachedThreshold, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onFilterChanged);
}

void MainWindow::refreshGrid() {
    QLayoutItem *child;
    while ((child = gridLayout->takeAt(0)) != nullptr) {
        if (child->widget()) delete child->widget();
        delete child;
    }
    currentCards.clear();

    displayedIndices = dataset.getFilteredIndices(currentLabelFilter, currentTypeFilter, currentBleachedThreshold);

    for (size_t i = 0; i < displayedIndices.size(); ++i) {
        size_t actualIndex = displayedIndices[i];
        QPixmap thumb = dataset.getThumbnail(actualIndex, THUMB_SIZE);

        auto *card = new ImageCard(thumb, dataset[actualIndex], THUMB_SIZE, currentBleachedThreshold);

        connect(card, &ImageCard::clicked, [this, i]() {
            onCardClicked(static_cast<int>(i));
        });
        connect(card, &ImageCard::rightClicked, [this, i]() {
            onCardRightClicked(static_cast<int>(i));
        });
        connect(card, &ImageCard::doubleClicked, [this, i]() {
            onCardDoubleClicked(static_cast<int>(i));
        });

        card->setSelected(selectedDisplayIndices.contains(static_cast<int>(i)));

        currentCards.push_back(card);
        gridLayout->addWidget(card, i / COLS, i % COLS);
    }
}

void MainWindow::openLabelDialog(int index) {
    ImageItem &item = dataset[index];

    LabelDialog dialog(item.label, item.confidence, item.autoLabeled, this);

    if (dialog.exec() == QDialog::Accepted) {
        int newLabel = dialog.selectedLabel();

        std::vector<size_t> targets;
        for (int dispIdx: selectedDisplayIndices) {
            if (dispIdx >= 0 && dispIdx < static_cast<int>(displayedIndices.size()))
                targets.push_back(displayedIndices[dispIdx]);
        }
        if (targets.empty())
            targets.push_back(static_cast<size_t>(index));

        for (size_t idx: targets) {
            ImageItem &target = dataset[idx];
            target.label = newLabel;
            target.autoLabeled = false;
            target.confidence = (newLabel != -1) ? 1.0f : 0.0f; // 100% since label is manual
            target.patches.clear();
        }

        selectedDisplayIndices.clear();

        // QTimer ensures that the LabelDialog is fully destroyed before refreshing UI
        // https://forum.qt.io/post/164318
        QTimer::singleShot(0, this, [this]() {
            refreshGrid();
            updateStatus();
        });
    }
}

void MainWindow::updateStatus() {
    auto stats = dataset.getStats();

    // Count healthy / bleached using current threshold
    int healthyCount = 0, bleachedCount = 0;
    for (size_t i = 0; i < dataset.size(); ++i) {
        const auto &item = dataset[i];
        if (item.label == -1) continue;

        // Check for patch analysis as first priotity
        if (item.isBleachedByPatches(currentBleachedThreshold)) bleachedCount++;
        else if (!item.patches.empty()) healthyCount++;
        else if (item.label == CoralLabels::HEALTHY) healthyCount++;
        else bleachedCount++;
    }

    int shown = static_cast<int>(displayedIndices.size());
    int total = stats.total;
    int selected = static_cast<int>(selectedDisplayIndices.size());

    QString status;
    if (shown != total)
        status = QString("%1/%2 shown").arg(shown).arg(total);
    else
        status = QString("%1 images").arg(total);

    if (selected > 0)
        status += QString(" | %1 selected").arg(selected);

    status += QString(" | %1 labeled (%2 auto-patch, %3 manual)")
            .arg(stats.labeled)
            .arg(stats.autoLabeled)
            .arg(stats.manual);

    if (stats.labeled > 0) {
        status += QString("  |  Healthy: %1   Bleached: %2")
                .arg(healthyCount).arg(bleachedCount);
    }

    if (!inference.isLoaded())
        status += " | No AI model";
    else
        status += " | Patch analysis ready";

    lblStatus->setText(status);

    if (stats.unlabeled() == 0 && stats.total > 0) {
        lblStatus->setStyleSheet(AppColors::Styles::statusComplete());
    } else {
        lblStatus->setStyleSheet(AppColors::Styles::textMuted());
    }

    // Enable or disabled based on state
    actAddImages->setEnabled(!dataset.getBasePath().isEmpty());
    btnStartLabeling->setEnabled(!dataset.empty() && inference.isLoaded());
    actSaveLabels->setEnabled(stats.labeled > 0);
    actRename->setEnabled(stats.labeled > 0);
    actDeleteImage->setEnabled(!selectedDisplayIndices.empty());
    actClearLabels->setEnabled(!dataset.empty());
}
