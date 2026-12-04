#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QElapsedTimer>

#include "src/core/Sudoku.h"
#include "src/core/SudokuPreprocessor.h"
#include "src/core/PolynomialModel.h"

class SudokuBoard;
class MsolveRunner;
class QPushButton;
class QLabel;
class QTimer;
class QComboBox;
class QVBoxLayout;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;

    Sudoku m_sudoku;
    SudokuBoard* m_board;
    MsolveRunner* m_msolveRunner;

    SudokuPreprocessor::Result m_preprocessResult;
    PolynomialModel m_polynomialModel{Sudoku(1)};

    QVector<QVector<int>> m_solutions;
    int m_currentSolutionIndex = -1;

    QVBoxLayout* m_mainLayout;
    QComboBox* m_sizeSelector;
    QComboBox* m_presetSelector;
    QPushButton* m_importJsonButton;

    QPushButton* m_previousSolutionButton;
    QPushButton* m_nextSolutionButton;
    QLabel* m_solutionLabel;

    QPushButton* m_solveButton;
    QPushButton* m_generateButton;
    QPushButton* m_validateButton;
    QPushButton* m_clearButton;

    QLabel* m_statusLabel;
    QLabel* m_timeLabel;

    QTimer* m_elapsedUpdateTimer;
    QElapsedTimer m_solverElapsedTimer;

    void loadBoardData(const QVector<int>& flatCells, int boardSize, const QString& sourceLabel);
    void loadPresetPuzzle(int presetIndex);
    void importJsonPuzzle();
    void generateRandomPuzzle();
    void changeBoardSize(int newSize);
    void displayCurrentSolution();
    void updateSolutionNavigation();

    void setSolverUiLocked(bool locked);
    void updateElapsedTime();
};

#endif // MAINWINDOW_H
