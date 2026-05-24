#ifndef IMAGECARD_H
#define IMAGECARD_H

#include <QWidget>
#include <QColor>
#include "../models/imageitem.h"
#include "../colors.h"

class QLabel;

class ImageCard : public QWidget {
    Q_OBJECT

public:
    ImageCard(const QPixmap &thumbnail, const ImageItem &item, int thumbSize, int partialThreshold = 1,
              QWidget *parent = nullptr);

    void updateImage(const QPixmap &thumbnail, const ImageItem &item);

    void updateStatus(const ImageItem &item);

    void setSelected(bool selected);

    bool isSelected() const { return selected; }

signals:
    void clicked();

    void rightClicked();

    void doubleClicked();

protected:
    void mousePressEvent(QMouseEvent *event) override;

    void mouseDoubleClickEvent(QMouseEvent *event) override;

    void focusInEvent(QFocusEvent *event) override;

    void focusOutEvent(QFocusEvent *event) override;

    void paintEvent(QPaintEvent *event) override;

private:
    QLabel *imgLabel;
    QLabel *nameLabel;
    QLabel *statusLabel;
    int thumbSize;
    bool selected = false;
    bool hasFocusRing = false;
    int partialThreshold = 1;
    QColor cardBgColor;
    QColor statusTextColor;
    bool labeledItem = false;

    static QString truncateFilename(const QString &filename, int maxLen = 12);

    QPixmap createBorderPixmap(const QPixmap &source, const ImageItem &item, int threshold);

    void updateSelectionStyle();

    void refreshTextStyles();
};

#endif // IMAGECARD_H
