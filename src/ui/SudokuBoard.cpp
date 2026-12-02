
#include "SudokuBoard.h"

#include <QLineEdit>
#include <QIntValidator>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QString>

#include <algorithm>
#include <cmath>

SudokuBoard::SudokuBoard(Sudoku& sudoku, QWidget* parent)
    : QWidget(parent),
    m_sudoku(sudoku)
{
    QSizePolicy policy(
        QSizePolicy::Expanding,
        QSizePolicy::Preferred
        );

    policy.setHeightForWidth(true);
    setSizePolicy(policy);

    buildGrid();
}

bool SudokuBoard::hasHeightForWidth() const
{
    return true;
}

int SudokuBoard::heightForWidth(int width) const
{
    return width;
}

void SudokuBoard::buildGrid()
{
    const int size = m_sudoku.size();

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
            cell->setMinimumSize(0, 0);

            cell->setMaxLength(
                QString::number(size).length()
                );

            cell->setValidator(
                new QIntValidator(0, size, cell)
                );

            updateCellStyle(cell, row, col, false);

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

void SudokuBoard::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);

    const int size = m_sudoku.size();

    // Reserve a small margin around the grid.
    const int availableWidth = width() - 8;
    const int availableHeight = height() - 8;

    // The grid is always square.
    const int availableSide = std::max(
        0,
        std::min(availableWidth, availableHeight)
        );

    // Use the same integer dimension for every cell.
    const int cellSize = availableSide / size;

    const int gridSide = cellSize * size;

    // Center the grid inside the widget.
    const int offsetX = (width() - gridSide) / 2;
    const int offsetY = (height() - gridSide) / 2;

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            QLineEdit* cell = m_cells[row][col];

            const int x = offsetX + col * cellSize;
            const int y = offsetY + row * cellSize;

            cell->setGeometry(
                x, y, cellSize, cellSize
                );

            updateCellStyle(
                cell,
                row,
                col,
                m_conflicts[row][col]
                );
        }
    }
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

    const int fontSize = std::clamp(
        cell->width() / 3,
        10,
        24
        );

    const QString style = QString(
                              "QLineEdit {"
                              "border-top: %1px solid #333333;"
                              "border-left: %2px solid #333333;"
                              "border-bottom: %3px solid #333333;"
                              "border-right: %4px solid #333333;"
                              "background-color: %5;"
                              "color: #202020;"
                              "font-size: %6px;"
                              "}"
                              "QLineEdit:focus {"
                              "background-color: #E8F0FE;"
                              "}"
                              )
                              .arg(top)
                              .arg(left)
                              .arg(bottom)
                              .arg(right)
                              .arg(background)
                              .arg(fontSize);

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
