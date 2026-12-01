
#ifndef SUDOKUVALIDATOR_H
#define SUDOKUVALIDATOR_H

#include "Sudoku.h"

#include <vector>

class SudokuValidator
{
public:
    static bool isValid(const Sudoku& sudoku);

    static bool isValidRow(const Sudoku& sudoku, int row);
    static bool isValidColumn(const Sudoku& sudoku, int col);
    static bool isValidBlock(const Sudoku& sudoku, int blockRow, int blockCol);
    static std::vector<std::vector<bool>> getConflicts(
        const Sudoku& sudoku
        );
};

#endif // SUDOKUVALIDATOR_H
