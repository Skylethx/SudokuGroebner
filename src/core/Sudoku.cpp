
#include "Sudoku.h"

#include <stdexcept>

#include <algorithm>

#include <cmath>
#include <stdexcept>
#include <algorithm>

Sudoku::Sudoku(int size)
    : m_size(size)
{
    if (size <= 0) {
        throw std::invalid_argument("Sudoku size must be positive");
    }

    int blockSize = static_cast<int>(std::sqrt(size));

    if (blockSize * blockSize != size) {
        throw std::invalid_argument("Sudoku size must be a perfect square");
    }

    m_grid.resize(size, std::vector<int>(size, 0));
}

int Sudoku::size() const
{
    return m_size;
}

int Sudoku::valueAt(int row, int col) const
{
    if (row < 0 || row >= m_size || col < 0 || col >= m_size) {
        throw std::out_of_range("Sudoku position out of range");
    }

    return m_grid[row][col];
}

bool Sudoku::setValue(int row, int col, int value)
{
    if (row < 0 || row >= m_size || col < 0 || col >= m_size) {
        return false;
    }

    if (value < 0 || value > m_size) {
        return false;
    }

    m_grid[row][col] = value;
    return true;
}

void Sudoku::clear()
{
    for (auto& row : m_grid) {
        std::fill(row.begin(), row.end(), 0);
    }
}

void rejectsInvalidSizes();
