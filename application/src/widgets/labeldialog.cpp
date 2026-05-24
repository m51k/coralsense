#include "labeldialog.h"
#include "../models/imageitem.h"
#include "../colors.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QDialogButtonBox>

LabelDialog::LabelDialog(int currentLabel, float confidence, bool wasAuto, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Manual Label Correction");
    setMinimumWidth(300);

    QVBoxLayout *layout = new QVBoxLayout(this);

    QString status = wasAuto ? "Auto-labeled" : (currentLabel != -1 ? "Manually labeled" : "Unlabeled");
    QLabel *statusLbl = new QLabel(QString("Current status: %1").arg(status));
    statusLbl->setStyleSheet(AppColors::Styles::textMuted());
    layout->addWidget(statusLbl);

    if (currentLabel != -1) {
        QString pred = currentLabel == CoralLabels::HEALTHY ? "Healthy" : "Bleached";

        QString predColor = (currentLabel == CoralLabels::HEALTHY)
                                ? AppColors::Healthy.name()
                                : AppColors::Bleached.name();

        QLabel *confLbl = new QLabel(QString("Prediction: %1 (confidence: %2%)")
            .arg(pred).arg(int(confidence * 100)));

        confLbl->setStyleSheet(QString("color: %1; font-weight: bold;").arg(predColor));
        layout->addWidget(confLbl);
    }

    layout->addWidget(new QLabel("Select correct label:"));
    combo = new QComboBox(this);
    combo->addItem("Unlabeled", -1);
    combo->addItem("Healthy", CoralLabels::HEALTHY);
    combo->addItem("Bleached", CoralLabels::BLEACHED);

    int idx = combo->findData(currentLabel);
    if (idx >= 0) combo->setCurrentIndex(idx);

    layout->addWidget(combo);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addWidget(buttons);
}

int LabelDialog::selectedLabel() const {
    return combo->currentData().toInt();
}
