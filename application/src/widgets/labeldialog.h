#ifndef LABELDIALOG_H
#define LABELDIALOG_H

#include <QDialog>

class QComboBox;

class LabelDialog : public QDialog {
    Q_OBJECT

public:
    LabelDialog(int currentLabel, float confidence, bool wasAuto, QWidget *parent = nullptr);

    int selectedLabel() const;

private:
    QComboBox *combo;
};

#endif // LABELDIALOG_H
