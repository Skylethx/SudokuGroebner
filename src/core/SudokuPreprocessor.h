#ifndef SUDOKUPREPROCESSOR_H
#define SUDOKUPREPROCESSOR_H

#include "Sudoku.h"

#include <utility>
#include <vector>

class SudokuPreprocessor
{
public:
    struct Result
    {
        Sudoku reducedBoard{1};
        bool consistent = true;
        std::vector<std::pair<int, int>> unknownCells;
        std::vector<std::vector<int>> candidates;
    };

    static Result run(const Sudoku& sudoku);
};

#endif 
