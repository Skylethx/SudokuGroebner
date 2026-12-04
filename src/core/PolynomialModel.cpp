#include "PolynomialModel.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <unordered_set>

PolynomialModel::PolynomialModel(const Sudoku& sudoku)
    : m_prep(SudokuPreprocessor::run(sudoku))
{
    buildVariableIndex();
}

PolynomialModel::PolynomialModel(const SudokuPreprocessor::Result& preprocessed)
    : m_prep(preprocessed)
{
    buildVariableIndex();
}

void PolynomialModel::buildVariableIndex()
{
    m_vars.clear();
    const int size = m_prep.reducedBoard.size();
    const std::size_t cellCount = m_prep.unknownCells.size();

    m_cellValueToVar.assign(cellCount, std::vector<int>(size + 1, -1));

    for (std::size_t u = 0; u < cellCount; ++u) {
        const auto [r, c] = m_prep.unknownCells[u];
        for (int v : m_prep.candidates[u]) {
            if (v < 1 || v > size) {
                continue;
            }
            const int varIdx = static_cast<int>(m_vars.size());
            m_vars.push_back({static_cast<int>(u), r, c, v});
            m_cellValueToVar[u][v] = varIdx;
        }
    }
}

int PolynomialModel::variableCount() const
{
    return static_cast<int>(m_vars.size());
}

const std::vector<PolynomialModel::BinaryVariable>& PolynomialModel::variables() const
{
    return m_vars;
}

std::string PolynomialModel::variableName(int varIndex)
{
    return "x" + std::to_string(varIndex + 1);
}

std::vector<std::string> PolynomialModel::booleanEquations() const
{
    std::vector<std::string> result;
    result.reserve(m_vars.size());

    for (std::size_t i = 0; i < m_vars.size(); ++i) {
        const std::string var = variableName(static_cast<int>(i));
        result.push_back(var + "^2-" + var);
    }

    return result;
}

std::vector<std::string> PolynomialModel::cellEquations() const
{
    std::vector<std::string> result;
    const std::size_t cellCount = m_prep.unknownCells.size();

    for (std::size_t u = 0; u < cellCount; ++u) {
        std::vector<int> vars;
        vars.reserve(m_prep.candidates[u].size());

        for (int v : m_prep.candidates[u]) {
            const int varIdx = m_cellValueToVar[u][v];
            if (varIdx >= 0) {
                vars.push_back(varIdx);
            }
        }

        if (vars.empty()) {
            continue;
        }

        std::sort(vars.begin(), vars.end());

        std::ostringstream sumEq;
        for (std::size_t i = 0; i < vars.size(); ++i) {
            if (i > 0) sumEq << "+";
            sumEq << variableName(vars[i]);
        }
        sumEq << "-1";
        result.push_back(sumEq.str());

        for (std::size_t a = 0; a < vars.size(); ++a) {
            for (std::size_t b = a + 1; b < vars.size(); ++b) {
                result.push_back(variableName(vars[a]) + "*" + variableName(vars[b]));
            }
        }
    }

    return result;
}

std::vector<std::string> PolynomialModel::unitEquations() const
{
    const int size = m_prep.reducedBoard.size();
    const int blockSize = static_cast<int>(std::sqrt(size));

    std::vector<std::vector<int>> cellToUnknownIdx(size, std::vector<int>(size, -1));
    for (std::size_t u = 0; u < m_prep.unknownCells.size(); ++u) {
        const auto [r, c] = m_prep.unknownCells[u];
        cellToUnknownIdx[r][c] = static_cast<int>(u);
    }

    std::vector<std::string> result;

    auto addUnit = [&](const std::vector<std::pair<int, int>>& cells) {
        for (int value = 1; value <= size; ++value) {
            bool alreadyPlaced = false;
            std::vector<int> vars;

            for (const auto& [r, c] : cells) {
                if (m_prep.reducedBoard.valueAt(r, c) == value) {
                    alreadyPlaced = true;
                    break;
                }
                const int u = cellToUnknownIdx[r][c];
                if (u >= 0 && m_cellValueToVar[u][value] >= 0) {
                    vars.push_back(m_cellValueToVar[u][value]);
                }
            }

            if (alreadyPlaced || vars.empty()) {
                continue;
            }

            std::sort(vars.begin(), vars.end());

            std::ostringstream sumEq;
            for (std::size_t i = 0; i < vars.size(); ++i) {
                if (i > 0) sumEq << "+";
                sumEq << variableName(vars[i]);
            }
            sumEq << "-1";
            result.push_back(sumEq.str());

            for (std::size_t a = 0; a < vars.size(); ++a) {
                for (std::size_t b = a + 1; b < vars.size(); ++b) {
                    result.push_back(variableName(vars[a]) + "*" + variableName(vars[b]));
                }
            }
        }
    };

    for (int r = 0; r < size; ++r) {
        std::vector<std::pair<int, int>> cells;
        cells.reserve(size);
        for (int c = 0; c < size; ++c) cells.push_back({r, c});
        addUnit(cells);
    }

    for (int c = 0; c < size; ++c) {
        std::vector<std::pair<int, int>> cells;
        cells.reserve(size);
        for (int r = 0; r < size; ++r) cells.push_back({r, c});
        addUnit(cells);
    }

    for (int br = 0; br < size; br += blockSize) {
        for (int bc = 0; bc < size; bc += blockSize) {
            std::vector<std::pair<int, int>> cells;
            cells.reserve(size);
            for (int r = br; r < br + blockSize; ++r) {
                for (int c = bc; c < bc + blockSize; ++c) {
                    cells.push_back({r, c});
                }
            }
            addUnit(cells);
        }
    }

    return result;
}

std::vector<std::string> PolynomialModel::equations() const
{
    std::vector<std::string> result;
    std::unordered_set<std::string> seen;

    auto appendUnique = [&](const std::vector<std::string>& batch) {
        for (const std::string& eq : batch) {
            if (seen.insert(eq).second) {
                result.push_back(eq);
            }
        }
    };

    appendUnique(cellEquations());
    appendUnique(unitEquations());
    appendUnique(booleanEquations());

    return result;
}

bool PolynomialModel::decodeSolution(
    const QVector<int>& rawBinaryValues,
    QVector<int>& fullBoard,
    QString* errorMessage) const
{
    const int expected = variableCount();
    if (rawBinaryValues.size() != expected) {
        if (errorMessage) {
            *errorMessage = "The solver returned an unexpected number of binary variables.";
        }
        return false;
    }

    const int size = m_prep.reducedBoard.size();
    const int cellCount = static_cast<int>(m_prep.unknownCells.size());

    fullBoard.resize(size * size);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            fullBoard[r * size + c] = m_prep.reducedBoard.valueAt(r, c);
        }
    }

    std::vector<int> assigned(cellCount, 0);

    for (int i = 0; i < expected; ++i) {
        const int bit = rawBinaryValues[i];
        if (bit != 0 && bit != 1) {
            if (errorMessage) {
                *errorMessage = "The solver returned a non-binary value.";
            }
            return false;
        }

        if (bit == 1) {
            const BinaryVariable& bv = m_vars[i];
            if (assigned[bv.cellIndex] != 0) {
                if (errorMessage) {
                    *errorMessage = "Multiple values were selected for the same cell.";
                }
                return false;
            }
            assigned[bv.cellIndex] = bv.value;
            fullBoard[bv.row * size + bv.col] = bv.value;
        }
    }

    for (int u = 0; u < cellCount; ++u) {
        if (assigned[u] < 1 || assigned[u] > size) {
            if (errorMessage) {
                *errorMessage = "An open cell did not receive a valid digit.";
            }
            return false;
        }
    }

    return true;
}
