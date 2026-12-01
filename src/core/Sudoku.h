
#ifndef SUDOKU_H
#define SUDOKU_H

#include <vector>

class Sudoku
{
public:
    explicit Sudoku(int size);

    int size() const;

    int valueAt(int row, int col) const;
    bool setValue(int row, int col, int value);

    void clear();

private:
    int m_size;
    std::vector<std::vector<int>> m_grid;
};

#endif // SUDOKU_H
