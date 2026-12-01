
#ifndef POLYNOMIALMODEL_H
#define POLYNOMIALMODEL_H

#include "Sudoku.h"

#include <string>
#include <vector>

class PolynomialModel
{
public:
    explicit PolynomialModel(const Sudoku& sudoku);

    std::vector<std::string> equations() const;

private:
    const Sudoku& m_sudoku;

    std::string variableName(int row, int col) const;

    std::vector<std::string> domainEquations() const;

    std::vector<std::string> unitEquations(
        const std::vector<std::pair<int, int>>& cells
        ) const;

    std::vector<std::string> clueEquations() const;

    std::string elementarySymmetricPolynomial(
        const std::vector<std::string>& variables,
        int degree
        ) const;

    long long elementarySymmetricConstant(int degree) const;
};

#endif // POLYNOMIALMODEL_H
