#include "PolynomialModel.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <unordered_set>

namespace {

void appendTerm(std::ostringstream& out,
                bool& firstTerm,
                long long coeff,
                const std::string& varA, int expA,
                const std::string& varB = "", int expB = 0)
{
    if (coeff == 0) {
        return;
    }

    if (!firstTerm) {
        out << (coeff > 0 ? "+" : "-");
    } else if (coeff < 0) {
        out << "-";
    }

    const long long absCoeff = coeff > 0 ? coeff : -coeff;
    const bool hasVars = (expA > 0 || expB > 0);

    if (!hasVars || absCoeff != 1) {
        out << absCoeff;
    }

    bool needStar = (absCoeff != 1);

    if (expA > 0) {
        if (needStar) out << "*";
        out << varA;
        if (expA > 1) out << "^" << expA;
        needStar = true;
    }

    if (expB > 0) {
        if (needStar) out << "*";
        out << varB;
        if (expB > 1) out << "^" << expB;
    }

    firstTerm = false;
}

bool shareAnyCandidate(const std::vector<int>& a, const std::vector<int>& b)
{
    std::size_t i = 0;
    std::size_t j = 0;

    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) return true;
        if (a[i] < b[j]) ++i;
        else ++j;
    }

    return false;
}

std::vector<int> candidateUnion(const std::vector<int>& a, const std::vector<int>& b)
{
    std::vector<int> result;
    result.reserve(a.size() + b.size());
    std::set_union(a.begin(), a.end(),
                   b.begin(), b.end(),
                   std::back_inserter(result));
    return result;
}

} // namespace

PolynomialModel::PolynomialModel(const Sudoku& sudoku)
    : m_prep(SudokuPreprocessor::run(sudoku))
{
}

PolynomialModel::PolynomialModel(const SudokuPreprocessor::Result& preprocessed)
    : m_prep(preprocessed)
{
}

int PolynomialModel::variableCount() const
{
    return static_cast<int>(m_prep.unknownCells.size());
}

std::string PolynomialModel::variableName(int varIndex)
{
    return "x" + std::to_string(varIndex + 1);
}

std::vector<long long> PolynomialModel::expandMonicFromRoots(
    const std::vector<int>& roots)
{
    std::vector<long long> coeffs = {1};

    for (int root : roots) {
        std::vector<long long> next(coeffs.size() + 1, 0);
        for (std::size_t k = 0; k < coeffs.size(); ++k) {
            next[k + 1] += coeffs[k];
            next[k] -= static_cast<long long>(root) * coeffs[k];
        }
        coeffs = std::move(next);
    }

    return coeffs;
}

std::vector<std::string> PolynomialModel::domainEquations() const
{
    std::vector<std::string> result;
    result.reserve(m_prep.unknownCells.size());

    for (std::size_t i = 0; i < m_prep.unknownCells.size(); ++i) {
        const auto coeffs = expandMonicFromRoots(m_prep.candidates[i]);
        const std::string var = variableName(static_cast<int>(i));

        std::ostringstream poly;
        bool firstTerm = true;

        for (int deg = static_cast<int>(coeffs.size()) - 1; deg >= 0; --deg) {
            appendTerm(poly, firstTerm, coeffs[deg], var, deg);
        }

        result.push_back(poly.str());
    }

    return result;
}

std::vector<std::string> PolynomialModel::pairDifferenceEquations() const
{
    const int size = m_prep.reducedBoard.size();
    const int blockSize = static_cast<int>(std::sqrt(size));
    const std::size_t varCount = m_prep.unknownCells.size();

    std::vector<std::string> result;

    for (std::size_t i = 0; i < varCount; ++i) {
        const auto [r1, c1] = m_prep.unknownCells[i];

        for (std::size_t j = i + 1; j < varCount; ++j) {
            const auto [r2, c2] = m_prep.unknownCells[j];

            const bool sameRow = (r1 == r2);
            const bool sameCol = (c1 == c2);
            const bool sameBlock =
                ((r1 / blockSize) == (r2 / blockSize)) &&
                ((c1 / blockSize) == (c2 / blockSize));

            if (!sameRow && !sameCol && !sameBlock) {
                continue;
            }

            if (!shareAnyCandidate(m_prep.candidates[i], m_prep.candidates[j])) {
                continue;
            }

            const std::vector<int> merged =
                candidateUnion(m_prep.candidates[i], m_prep.candidates[j]);

            const auto coeffs = expandMonicFromRoots(merged);
            const std::string varI = variableName(static_cast<int>(i));
            const std::string varJ = variableName(static_cast<int>(j));

            std::ostringstream poly;
            bool firstTerm = true;

            for (int k = static_cast<int>(coeffs.size()) - 1; k >= 1; --k) {
                if (coeffs[k] == 0) continue;

                for (int t = 0; t < k; ++t) {
                    appendTerm(poly, firstTerm, coeffs[k], varI, k - 1 - t, varJ, t);
                }
            }

            result.push_back(poly.str());
        }
    }

    return result;
}

std::vector<std::string> PolynomialModel::unitSumEquations() const
{
    const int size = m_prep.reducedBoard.size();
    const int blockSize = static_cast<int>(std::sqrt(size));
    const int totalUnitSum = size * (size + 1) / 2;

    std::vector<std::vector<int>> cellToVar(size, std::vector<int>(size, -1));
    for (std::size_t i = 0; i < m_prep.unknownCells.size(); ++i) {
        const auto [r, c] = m_prep.unknownCells[i];
        cellToVar[r][c] = static_cast<int>(i);
    }

    std::vector<std::string> result;

    auto addUnitSum = [&](const std::vector<std::pair<int, int>>& cells) {
        std::vector<int> vars;
        int placedSum = 0;

        for (const auto& [r, c] : cells) {
            const int value = m_prep.reducedBoard.valueAt(r, c);
            if (value != 0) {
                placedSum += value;
            } else if (cellToVar[r][c] >= 0) {
                vars.push_back(cellToVar[r][c]);
            }
        }

        if (vars.empty()) {
            return;
        }

        std::sort(vars.begin(), vars.end());

        std::ostringstream eq;
        for (std::size_t i = 0; i < vars.size(); ++i) {
            if (i > 0) eq << "+";
            eq << variableName(vars[i]);
        }

        const int missingSum = totalUnitSum - placedSum;
        eq << "-" << missingSum;
        result.push_back(eq.str());
    };

    for (int r = 0; r < size; ++r) {
        std::vector<std::pair<int, int>> cells;
        for (int c = 0; c < size; ++c) cells.push_back({r, c});
        addUnitSum(cells);
    }

    for (int c = 0; c < size; ++c) {
        std::vector<std::pair<int, int>> cells;
        for (int r = 0; r < size; ++r) cells.push_back({r, c});
        addUnitSum(cells);
    }

    for (int br = 0; br < size; br += blockSize) {
        for (int bc = 0; bc < size; bc += blockSize) {
            std::vector<std::pair<int, int>> cells;
            for (int r = br; r < br + blockSize; ++r) {
                for (int c = bc; c < bc + blockSize; ++c) {
                    cells.push_back({r, c});
                }
            }
            addUnitSum(cells);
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

    appendUnique(unitSumEquations());
    appendUnique(domainEquations());
    appendUnique(pairDifferenceEquations());

    return result;
}
