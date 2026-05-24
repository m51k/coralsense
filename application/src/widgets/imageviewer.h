#ifndef IMAGEVIEWER_H
#define IMAGEVIEWER_H

#include <QDialog>
#include <vector>
#include "../models/imageitem.h"

class QLabel;
class QPushButton;
class QGridLayout;
class ImageDataset;
class QKeyEvent;

class ImageViewer : public QDialog {
    Q_OBJECT

public:
    ImageViewer(ImageDataset &dataset, const std::vector<size_t> &datasetIndices,
                size_t currentIndex, int partialThreshold = 1, QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void previousImage();

    void nextImage();

    void updateView();

    void togglePatchOverlay();

    void editLabel();

private:
    void setupUI();

    void createPatchGrid();

    QWidget *createPatchWidget(const PatchResult &patch, const QImage &sourceImage);

    ImageDataset &dataset;
    std::vector<size_t> indices;
    size_t currentIdx;

    QLabel *imageLabel;
    QLabel *infoLabel;
    QLabel *filenameLabel;
    QPushButton *prevBtn;
    QPushButton *nextBtn;
    QPushButton *patchToggleBtn;
    QPushButton *editLabelBtn;
    QGridLayout *patchGrid;
    QWidget *patchContainer;

    bool showPatches = true;
    int partialThreshold = 1;
    QPixmap currentPixmap;
};

#endif // IMAGEVIEWER_H
