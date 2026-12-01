
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>

#include "src/core/Sudoku.h"

class SudokuBoard;
class MsolveRunner;
class QPushButton;
class QLabel;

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

    QVector<QVector<int>> m_solutions;
    int m_currentSolutionIndex = -1;

    QPushButton* m_previousSolutionButton;
    QPushButton* m_nextSolutionButton;
    QLabel* m_solutionLabel;

    void displayCurrentSolution();
    void updateSolutionNavigation();
};

#endif // MAINWINDOW_H