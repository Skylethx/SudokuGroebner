#include <cmath>

#include "SudokuValidator.h"

#include <vector>
#include <utility>

namespace
{
bool hasNoDuplicates(const std::vector<int>& values, int size)
{
    std::vector<bool> seen(size + 1, false);

    for (int value : values) {
        if (value == 0)
            continue;

        if (value < 1 || value > size)
            return false;

        if (seen[value])
            return false;

        seen[value] = true;
    }

    return true;
}
}

bool SudokuValidator::isValidRow(const Sudoku& sudoku, int row)
{
    int size = sudoku.size();

    if (row < 0 || row >= size)
        return false;

    std::vector<int> values;

    for (int col = 0; col < size; ++col)
        values.push_back(sudoku.valueAt(row, col));

    return hasNoDuplicates(values, size);
}

bool SudokuValidator::isValidColumn(const Sudoku& sudoku, int col)
{
    int size = sudoku.size();

    if (col < 0 || col >= size)
        return false;

    std::vector<int> values;

    for (int row = 0; row < size; ++row)
        values.push_back(sudoku.valueAt(row, col));

    return hasNoDuplicates(values, size);
}

bool SudokuValidator::isValidBlock(
    const Sudoku& sudoku,
    int blockRow,
    int blockCol)
{
    int size = sudoku.size();
    int blockSize = static_cast<int>(std::sqrt(size));

    if (blockRow < 0 || blockRow >= blockSize ||
        blockCol < 0 || blockCol >= blockSize)
        return false;

    std::vector<int> values;

    int startRow = blockRow * blockSize;
    int startCol = blockCol * blockSize;

    for (int row = startRow; row < startRow + blockSize; ++row) {
        for (int col = startCol; col < startCol + blockSize; ++col) {
            values.push_back(sudoku.valueAt(row, col));
        }
    }

    return hasNoDuplicates(values, size);
}

bool SudokuValidator::isValid(const Sudoku& sudoku)
{
    int size = sudoku.size();
    int blockSize = static_cast<int>(std::sqrt(size));

    for (int i = 0; i < size; ++i) {
        if (!isValidRow(sudoku, i))
            return false;

        if (!isValidColumn(sudoku, i))
            return false;
    }

    for (int blockRow = 0; blockRow < blockSize; ++blockRow) {
        for (int blockCol = 0; blockCol < blockSize; ++blockCol) {
            if (!isValidBlock(sudoku, blockRow, blockCol))
                return false;
        }
    }

    return true;
}


std::vector<std::vector<bool>> SudokuValidator::getConflicts(
    const Sudoku& sudoku)
{
    int size = sudoku.size();

    std::vector<std::vector<bool>> conflicts(
        size, std::vector<bool>(size, false)
        );

    auto checkUnit = [&](const std::vector<std::pair<int, int>>& cells) {
        std::vector<std::vector<std::pair<int, int>>> positions(
            size + 1
            );

        for (const auto& [row, col] : cells) {
            int value = sudoku.valueAt(row, col);

            if (value == 0)
                continue;

            if (value < 1 || value > size) {
                conflicts[row][col] = true;
                continue;
            }

            positions[value].push_back({row, col});
        }

        for (const auto& occurrences : positions) {
            if (occurrences.size() > 1) {
                for (const auto& [row, col] : occurrences) {
                    conflicts[row][col] = true;
                }
            }
        }
    };

    // Revisar filas.
    for (int row = 0; row < size; ++row) {
        std::vector<std::pair<int, int>> cells;

        for (int col = 0; col < size; ++col)
            cells.push_back({row, col});

        checkUnit(cells);
    }

    // Revisar columnas.
    for (int col = 0; col < size; ++col) {
        std::vector<std::pair<int, int>> cells;

        for (int row = 0; row < size; ++row)
            cells.push_back({row, col});

        checkUnit(cells);
    }

    // Revisar bloques.
    int blockSize = static_cast<int>(std::sqrt(size));

    for (int blockRow = 0; blockRow < size; blockRow += blockSize) {
        for (int blockCol = 0; blockCol < size; blockCol += blockSize) {
            std::vector<std::pair<int, int>> cells;

            for (int row = blockRow; row < blockRow + blockSize; ++row) {
                for (int col = blockCol; col < blockCol + blockSize; ++col) {
                    cells.push_back({row, col});
                }
            }

            checkUnit(cells);
        }
    }

    return conflicts;
}

