
#ifndef SUDOKUBOARD_H
#define SUDOKUBOARD_H

#include <QWidget>
#include <vector>

#include "../core/Sudoku.h"

class QLineEdit;
class QResizeEvent;

class SudokuBoard : public QWidget
{
    Q_OBJECT

public:
    explicit SudokuBoard(Sudoku& sudoku, QWidget* parent = nullptr);

    void refresh();

    void setConflicts(
        const std::vector<std::vector<bool>>& conflicts
        );

    void captureClues();
    void clearClues();

protected:
    void resizeEvent(QResizeEvent* event) override;

    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;

private:
    Sudoku& m_sudoku;

    std::vector<std::vector<QLineEdit*>> m_cells;
    std::vector<std::vector<bool>> m_conflicts;
    std::vector<std::vector<bool>> m_clues;

    bool m_cluesCaptured = false;

    void buildGrid();

    void updateCellStyle(
        QLineEdit* cell,
        int row,
        int col,
        bool hasConflict
        );
};

#endif // SUDOKUBOARD_H
