
#include "SudokuBoard.h"

#include <QGridLayout>
#include <QLineEdit>
#include <QIntValidator>
#include <QString>

#include <cmath>

SudokuBoard::SudokuBoard(Sudoku& sudoku, QWidget* parent)
    : QWidget(parent),
    m_sudoku(sudoku)
{
    buildGrid();
}

void SudokuBoard::buildGrid()
{
    const int size = m_sudoku.size();

    auto* gridLayout = new QGridLayout(this);

    gridLayout->setSpacing(0);
    gridLayout->setContentsMargins(4, 4, 4, 4);

    m_cells.resize(size);
    m_conflicts.assign(
        size, std::vector<bool>(size, false)
        );
    m_clues.assign(
        size, std::vector<bool>(size, false)
        );

    for (int row = 0; row < size; ++row) {
        m_cells[row].resize(size);

        for (int col = 0; col < size; ++col) {
            auto* cell = new QLineEdit(this);

            cell->setAlignment(Qt::AlignCenter);
            cell->setMinimumSize(42, 42);
            cell->setMaxLength(
                QString::number(size).length()
                );

            cell->setValidator(
                new QIntValidator(0, size, cell)
                );

            updateCellStyle(cell, row, col, false);

            gridLayout->addWidget(cell, row, col);

            m_cells[row][col] = cell;

            connect(cell, &QLineEdit::editingFinished,
                    this, [this, cell, row, col]() {

                        if (m_clues[row][col]) {
                            refresh();
                            return;
                        }

                        const QString text = cell->text();

                        int value = 0;

                        if (!text.isEmpty()) {
                            bool ok = false;
                            value = text.toInt(&ok);

                            if (!ok || value < 0 ||
                                value > m_sudoku.size()) {
                                refresh();
                                return;
                            }
                        }

                        m_sudoku.setValue(row, col, value);

                        cell->setText(
                            value == 0
                                ? QString()
                                : QString::number(value)
                            );
                    });
        }
    }

    refresh();
}

void SudokuBoard::updateCellStyle(
    QLineEdit* cell,
    int row,
    int col,
    bool hasConflict)
{
    const int blockSize = static_cast<int>(
        std::sqrt(m_sudoku.size())
        );

    const int top = (row % blockSize == 0) ? 2 : 1;
    const int left = (col % blockSize == 0) ? 2 : 1;
    const int bottom = ((row + 1) % blockSize == 0) ? 2 : 1;
    const int right = ((col + 1) % blockSize == 0) ? 2 : 1;

    QString background;

    if (hasConflict) {
        background = "#FFD6D6";
    } else if (m_clues[row][col]) {
        background = "#DCEBFF";
    } else {
        background = "white";
    }

    const QString style = QString(
                              "QLineEdit {"
                              "border-top: %1px solid #333333;"
                              "border-left: %2px solid #333333;"
                              "border-bottom: %3px solid #333333;"
                              "border-right: %4px solid #333333;"
                              "background-color: %5;"
                              "color: #202020;"
                              "font-size: 16px;"
                              "}"
                              "QLineEdit:focus {"
                              "background-color: #E8F0FE;"
                              "}"
                              ).arg(top)
                              .arg(left)
                              .arg(bottom)
                              .arg(right)
                              .arg(background);

    cell->setStyleSheet(style);
}

void SudokuBoard::setConflicts(
    const std::vector<std::vector<bool>>& conflicts)
{
    const int size = m_sudoku.size();

    if (static_cast<int>(conflicts.size()) != size) {
        m_conflicts.assign(
            size, std::vector<bool>(size, false)
            );
    } else {
        m_conflicts = conflicts;
    }

    refresh();
}

void SudokuBoard::captureClues()
{
    if (m_cluesCaptured)
        return;

    const int size = m_sudoku.size();

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            const bool isClue =
                m_sudoku.valueAt(row, col) != 0;

            m_clues[row][col] = isClue;

            m_cells[row][col]->setReadOnly(isClue);
        }
    }

    m_cluesCaptured = true;

    refresh();
}

void SudokuBoard::clearClues()
{
    const int size = m_sudoku.size();

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            m_clues[row][col] = false;
            m_cells[row][col]->setReadOnly(false);
        }
    }

    m_cluesCaptured = false;

    refresh();
}

void SudokuBoard::refresh()
{
    const int size = m_sudoku.size();

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            const int value = m_sudoku.valueAt(row, col);

            m_cells[row][col]->setText(
                value == 0
                    ? QString()
                    : QString::number(value)
                );

            updateCellStyle(
                m_cells[row][col],
                row,
                col,
                m_conflicts[row][col]
                );
        }
    }
}