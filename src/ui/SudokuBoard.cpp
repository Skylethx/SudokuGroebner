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

    const int availableWidth = width() - 12;
    const int availableHeight = height() - 12;

    const int availableSide = std::max(
        0,
        std::min(availableWidth, availableHeight)
        );

    const int cellSize = availableSide / size;
    const int gridSide = cellSize * size;

    const int offsetX = (width() - gridSide) / 2;
    const int offsetY = (height() - gridSide) / 2;

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            QLineEdit* cell = m_cells[row][col];

            const int x = offsetX + col * cellSize;
            const int y = offsetY + row * cellSize;

            cell->setGeometry(x, y, cellSize, cellSize);

            updateCellStyle(
                cell,
                row,
                col,
                m_conflicts[row][col]
                );
        }
    }
}

void SudokuBoard::updateCellStyle(QLineEdit* cell, int row, int col, bool hasConflict)
{
    const int size = m_sudoku.size();
    const int b = static_cast<int>(std::sqrt(size));
    const int t = (row == 0) ? 3 : ((row % b == 0) ? 2 : 1);
    const int l = (col == 0) ? 3 : ((col % b == 0) ? 2 : 1);
    const int bt = (row == size - 1) ? 3 : (((row + 1) % b == 0) ? 2 : 1);
    const int r = (col == size - 1) ? 3 : (((col + 1) % b == 0) ? 2 : 1);
    const QString tc = (row % b == 0) ? "#10B981" : "#2A3241";
    const QString lc = (col % b == 0) ? "#10B981" : "#2A3241";
    const QString bc = ((row + 1) % b == 0) ? "#10B981" : "#2A3241";
    const QString rc = ((col + 1) % b == 0) ? "#10B981" : "#2A3241";

    QString bg = hasConflict ? "#451A24" : (m_clues[row][col] ? "#232A38" : "#161A22");
    QString fg = hasConflict ? "#FDA4AF" : (m_clues[row][col] ? "#F8FAFC" : "#34D399");
    QString fw = m_clues[row][col] || hasConflict ? "700" : "600";
    const int fs = std::clamp(cell->width() / 3, 11, 25);

    cell->setStyleSheet(QString(
        "QLineEdit { border-top:%1px solid %2; border-left:%3px solid %4; border-bottom:%5px solid %6; border-right:%7px solid %8;"
        " background-color:%9; color:%10; font-size:%11px; font-weight:%12; selection-background-color:#10B981; }"
        "QLineEdit:focus { background-color:#1E293B; border:2px solid #34D399; }"
    ).arg(t).arg(tc).arg(l).arg(lc).arg(bt).arg(bc).arg(r).arg(rc).arg(bg).arg(fg).arg(fs).arg(fw));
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
