#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSet>
#include <vector>
#include <QPointer>
#include "models/imagedataset.h"
#include "models/modelinference.h"
#include "widgets/imagecard.h"

class QWidget;
class QVBoxLayout;
class QHBoxLayout;
class QGridLayout;
class QPushButton;
class QLabel;
class QScrollArea;
class QComboBox;
class QSpinBox;
class QToolBar;
class QAction;

// MainWindow Class header file
// This is class that controls the UI

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    // Constructor
    // parent is null pointer because this is a top-level window, not attached to another widget
    explicit MainWindow(QWidget *parent = nullptr);
    // Destructor
    // cleans up remaining open image viewer dialogues
    ~MainWindow();

private slots:
    // File Menu operations
    void selectFolder();
    void startLabeling();
    void renameFiles();
    void saveLabels();
    void addImages();

    // Edit Menu Operations
    void deleteCurrentImage();
    void clearLabels();
    void onCardClicked(int displayIndex);
    void onCardRightClicked(int displayIndex);
    void onCardDoubleClicked(int displayIndex);
    void onFilterChanged();

private:
    // UI operations
    void setupUI();
    void refreshGrid();
    void openLabelDialog(int index);
    void updateStatus();

    // Dataset & AI Model
    ImageDataset dataset;
    ModelInference inference;

    // UI - toolbar
    QToolBar  *mainToolBar{};

    // UI - File Menu
    QAction   *actOpenFolder{};
    QAction   *actAddImages{};
    QAction   *actSaveLabels{};
    QAction   *actRename{};

    // UI - Edit Menu
    QAction   *actDeleteImage{};
    QAction   *actClearLabels{};
    QLabel    *lblStatus{};

    // UI - main control area
    QPushButton *btnStartLabeling{};

    // UI - filter bar
    QComboBox *comboLabelFilter{};
    QComboBox *comboTypeFilter{};
    QSpinBox  *spinBleachedThreshold{};

    // UI - grid
    QWidget     *centralWidget{};
    QScrollArea *scrollArea{};
    QWidget     *gridWidget{};
    QGridLayout *gridLayout{};

    // State
    std::vector<ImageCard*>  currentCards;
    std::vector<size_t>      displayedIndices;
    QSet<int>                selectedDisplayIndices;
    // -1: all, 1: healthy, 0: bleached
    int currentLabelFilter       = -1;
    // -1: all, 0: manual, 1: auto, 2: unlabelled
    int currentTypeFilter        = -1;
    int currentBleachedThreshold =  1;

    // Track open viewers to prevent dangling references
    QList<QPointer<QDialog>> openViewers;

    // Constants
    static constexpr int THUMB_SIZE = 150;
    static constexpr int COLS       = 6;
};

#endif // MAINWINDOW_H
