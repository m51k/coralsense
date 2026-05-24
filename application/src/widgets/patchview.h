#ifndef PATCHVIEW_H
#define PATCHVIEW_H

#include <QDialog>
#include "../models/imageitem.h"

class QLabel;
class QGridLayout;

class PatchView : public QDialog {
    Q_OBJECT

public:
    explicit PatchView(const ImageItem &item, int partialThreshold = 1, QWidget *parent = nullptr);

    virtual ~PatchView() = default;

private:
    void setupUI(const ImageItem &item, int partialThreshold);

    QWidget *createPatchWidget(const PatchResult &patch, const QImage &sourceImage);

    QLabel *overallLabel;
};

#endif // PATCHVIEW_H
