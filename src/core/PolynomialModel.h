#ifndef POLYNOMIALMODEL_H
#define POLYNOMIALMODEL_H

#include "Sudoku.h"
#include "SudokuPreprocessor.h"

#include <string>
#include <vector>

class PolynomialModel
{
public:
    explicit PolynomialModel(const Sudoku& sudoku);
    explicit PolynomialModel(const SudokuPreprocessor::Result& preprocessed);

    int variableCount() const;
    std::vector<std::string> equations() const;

private:
    SudokuPreprocessor::Result m_prep;

    static std::string variableName(int varIndex);
    static std::vector<long long> expandMonicFromRoots(const std::vector<int>& roots);

    std::vector<std::string> domainEquations() const;
    std::vector<std::string> pairDifferenceEquations() const;
    std::vector<std::string> unitSumEquations() const;
};

#endif // POLYNOMIALMODEL_H
