
#include "PolynomialModel.h"

#include <cmath>
#include <sstream>
#include <stdexcept>
#include <utility>

PolynomialModel::PolynomialModel(const Sudoku& sudoku)
    : m_sudoku(sudoku)
{
}

std::string PolynomialModel::variableName(
    int row, int col) const
{
    return "x" + std::to_string(row * m_sudoku.size() + col + 1);
}




std::vector<std::string> PolynomialModel::domainEquations() const
{
    int size = m_sudoku.size();

    std::vector<std::string> equations;
    equations.reserve(size * size);

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            std::ostringstream polynomial;

            std::string variable = variableName(row, col);

            polynomial << variable << "^" << size;

            for (int degree = 1; degree <= size; ++degree) {
                long long coefficient =
                    elementarySymmetricConstant(degree);

                if (degree % 2 == 1)
                    coefficient = -coefficient;

                polynomial << (coefficient >= 0 ? "+" : "-");

                long long absoluteCoefficient =
                    coefficient >= 0 ? coefficient : -coefficient;

                int exponent = size - degree;

                if (absoluteCoefficient != 1 || exponent == 0)
                    polynomial << absoluteCoefficient;

                if (exponent > 0) {
                    if (absoluteCoefficient != 1)
                        polynomial << "*";

                    polynomial << variable;

                    if (exponent > 1)
                        polynomial << "^" << exponent;
                }
            }

            equations.push_back(polynomial.str());
        }
    }

    return equations;
}




std::string PolynomialModel::elementarySymmetricPolynomial(
    const std::vector<std::string>& variables,
    int degree) const
{
    if (degree < 1 || degree > static_cast<int>(variables.size()))
        throw std::invalid_argument("Invalid polynomial degree");

    std::vector<std::string> terms;

    auto generate = [&](auto&& self,
                        int start,
                        int remaining,
                        std::string product) -> void {
        if (remaining == 0) {
            terms.push_back(product);
            return;
        }

        for (int i = start;
             i <= static_cast<int>(variables.size()) - remaining;
             ++i) {
            std::string nextProduct = product.empty()
            ? variables[i]
            : product + "*" + variables[i];

            self(self, i + 1, remaining - 1, nextProduct);
        }
    };

    generate(generate, 0, degree, "");

    std::ostringstream result;

    for (std::size_t i = 0; i < terms.size(); ++i) {
        if (i > 0)
            result << "+";

        result << terms[i];
    }

    return result.str();
}

long long PolynomialModel::elementarySymmetricConstant(
    int degree) const
{
    int size = m_sudoku.size();

    std::vector<long long> coefficients(degree + 1, 0);

    coefficients[0] = 1;

    for (int value = 1; value <= size; ++value) {
        for (int k = degree; k >= 1; --k) {
            coefficients[k] += value * coefficients[k - 1];
        }
    }

    return coefficients[degree];
}

std::vector<std::string> PolynomialModel::unitEquations(
    const std::vector<std::pair<int, int>>& cells) const
{
    int size = m_sudoku.size();

    std::vector<std::string> variables;
    variables.reserve(size);

    for (const auto& [row, col] : cells)
        variables.push_back(variableName(row, col));

    std::vector<std::string> equations;
    equations.reserve(size);

    for (int degree = 1; degree <= size; ++degree) {
        std::string polynomial =
            elementarySymmetricPolynomial(variables, degree);

        long long constant =
            elementarySymmetricConstant(degree);

        equations.push_back(
            polynomial + "-" + std::to_string(constant)
            );
    }

    return equations;
}

std::vector<std::string> PolynomialModel::clueEquations() const
{
    int size = m_sudoku.size();

    std::vector<std::string> equations;

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            int value = m_sudoku.valueAt(row, col);

            if (value == 0)
                continue;

            equations.push_back(
                variableName(row, col) +
                "-" + std::to_string(value)
                );
        }
    }

    return equations;
}

std::vector<std::string> PolynomialModel::equations() const
{
    int size = m_sudoku.size();
    int blockSize = static_cast<int>(std::sqrt(size));

    std::vector<std::string> result;

    // Restricciones de dominio.
    auto domains = domainEquations();

    result.insert(
        result.end(), domains.begin(), domains.end()
        );

    // Restricciones de filas.
    for (int row = 0; row < size; ++row) {
        std::vector<std::pair<int, int>> cells;

        for (int col = 0; col < size; ++col)
            cells.push_back({row, col});

        auto equations = unitEquations(cells);

        result.insert(
            result.end(), equations.begin(), equations.end()
            );
    }

    // Restricciones de columnas.
    for (int col = 0; col < size; ++col) {
        std::vector<std::pair<int, int>> cells;

        for (int row = 0; row < size; ++row)
            cells.push_back({row, col});

        auto equations = unitEquations(cells);

        result.insert(
            result.end(), equations.begin(), equations.end()
            );
    }

    // Restricciones de bloques.
    for (int blockRow = 0; blockRow < size; blockRow += blockSize) {
        for (int blockCol = 0; blockCol < size; blockCol += blockSize) {
            std::vector<std::pair<int, int>> cells;

            for (int row = blockRow;
                 row < blockRow + blockSize;
                 ++row) {
                for (int col = blockCol;
                     col < blockCol + blockSize;
                     ++col) {
                    cells.push_back({row, col});
                }
            }

            auto equations = unitEquations(cells);

            result.insert(
                result.end(), equations.begin(), equations.end()
                );
        }
    }

    // Restricciones de pistas.
    auto clues = clueEquations();

    result.insert(
        result.end(), clues.begin(), clues.end()
        );

    return result;
}
