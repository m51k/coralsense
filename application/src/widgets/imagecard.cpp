#include "imagecard.h"
#include "../colors.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QMouseEvent>
#include <QFocusEvent>

ImageCard::ImageCard(const QPixmap &thumbnail, const ImageItem &item, int thumbSize, int partialThreshold,
                     QWidget *parent)
    : QWidget(parent), thumbSize(thumbSize), selected(false), hasFocusRing(false), partialThreshold(partialThreshold),
      cardBgColor(AppColors::UnlabeledBg), statusTextColor(AppColors::Pending), labeledItem(false) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(5);
    layout->setContentsMargins(5, 5, 5, 5);

    imgLabel = new QLabel();
    imgLabel->setFixedSize(thumbSize, thumbSize);
    imgLabel->setScaledContents(false);
    updateImage(thumbnail, item);

    nameLabel = new QLabel(truncateFilename(item.filename));
    nameLabel->setAlignment(Qt::AlignCenter);

    statusLabel = new QLabel();
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setWordWrap(true);
    updateStatus(item);

    layout->addWidget(imgLabel, 0, Qt::AlignCenter);
    layout->addWidget(nameLabel);
    layout->addWidget(statusLabel);

    updateSelectionStyle();
}

void ImageCard::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        emit clicked();
    } else if (event->button() == Qt::RightButton) {
        emit rightClicked();
    }
    QWidget::mousePressEvent(event);
}

void ImageCard::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        emit doubleClicked();
    }
    QWidget::mouseDoubleClickEvent(event);
}

void ImageCard::setSelected(bool sel) {
    if (selected != sel) {
        selected = sel;
        if (selected) {
            setFocus(Qt::OtherFocusReason);
        } else {
            hasFocusRing = false;
        }
        refreshTextStyles();
        updateSelectionStyle();
    }
}

void ImageCard::updateSelectionStyle() {
    update();
}

void ImageCard::focusInEvent(QFocusEvent *event) {
    hasFocusRing = true;
    update();
    QWidget::focusInEvent(event);
}

void ImageCard::focusOutEvent(QFocusEvent *event) {
    hasFocusRing = false;
    update();
    QWidget::focusOutEvent(event);
}

void ImageCard::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QColor bgColor;
    QColor borderColor;
    int borderWidth = 0;

    if (selected) {
        bgColor = AppColors::Selected;
        borderColor = AppColors::SelectedBorder;
        borderWidth = 3;
    } else {
        bgColor = cardBgColor.isValid() ? cardBgColor : AppColors::UnlabeledBg;
        borderColor = AppColors::Transparent;
    }

    QRect rect = this->rect().adjusted(1, 1, -1, -1);

    painter.fillRect(rect, bgColor);

    if (selected && borderWidth > 0) {
        QPen pen(borderColor);
        pen.setWidth(borderWidth);
        painter.setPen(pen);
        painter.drawRect(rect.adjusted(borderWidth / 2, borderWidth / 2, -borderWidth / 2, -borderWidth / 2));
    }

    if (hasFocusRing) {
        QPen focusPen(selected ? AppColors::TextWhite : AppColors::FocusColor);
        focusPen.setWidth(AppColors::FocusBorderWidth);
        painter.setPen(focusPen);
        QRect focusRect = rect.adjusted(-1, -1, 1, 1);
        painter.drawRect(focusRect);
    }
}

void ImageCard::updateImage(const QPixmap &thumbnail, const ImageItem &item) {
    QPixmap bordered = createBorderPixmap(thumbnail, item, partialThreshold);
    imgLabel->setPixmap(bordered);
}

void ImageCard::updateStatus(const ImageItem &item) {
    statusTextColor = item.getStatusColor(partialThreshold);
    labeledItem = (item.label != -1);
    cardBgColor = QColor(item.getBackgroundColor(partialThreshold));

    statusLabel->setText(item.getStatusText(partialThreshold));
    refreshTextStyles();
    update();
}

void ImageCard::refreshTextStyles() {
    if (selected) {
        nameLabel->setStyleSheet(QString("%1 font-size: 10px;").arg(AppColors::Styles::textWhite()));
        QString s = QString("%1 font-size: 10px;").arg(AppColors::Styles::textWhite());
        if (labeledItem) s += " font-weight: bold;";
        statusLabel->setStyleSheet(s);
    } else {
        nameLabel->setStyleSheet(QString("color: %1; font-size: 10px;").arg(statusTextColor.name()));
        QString s = QString("color: %1; font-size: 10px;").arg(statusTextColor.name());
        if (labeledItem) s += " font-weight: bold;";
        statusLabel->setStyleSheet(s);
    }
}

QString ImageCard::truncateFilename(const QString &filename, int maxLen) {
    if (filename.length() <= maxLen) return filename;
    return filename.left(maxLen) + "...";
}

QPixmap ImageCard::createBorderPixmap(const QPixmap &source, const ImageItem &item, int threshold) {
    QPixmap result(thumbSize, thumbSize);
    result.fill(AppColors::Transparent);

    QPainter painter(&result);

    QColor borderColor;
    if (item.label == -1)
        borderColor = AppColors::Unlabeled;
    else if (item.isBleachedByPatches(threshold))
        borderColor = AppColors::Bleached;
    else if (item.label == CoralLabels::HEALTHY)
        borderColor = AppColors::Healthy;
    else
        borderColor = AppColors::Bleached;

    int borderWidth = item.autoLabeled ? AppColors::AutoBorderWidth : AppColors::ManualBorderWidth;

    painter.fillRect(result.rect(), borderColor);

    if (!source.isNull()) {
        QRect innerRect(borderWidth, borderWidth,
                        thumbSize - 2 * borderWidth,
                        thumbSize - 2 * borderWidth);
        painter.drawPixmap(innerRect, source);
    } else {
        painter.setPen(AppColors::TextWhite);
        painter.drawText(result.rect(), Qt::AlignCenter, "No Image");
    }

    painter.end();
    return result;
}
