#include "SudokuPreprocessor.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <stdexcept>

namespace {

uint32_t bitFor(int value)
{
    return 1u << value;
}

int countBits(uint32_t mask)
{
    int count = 0;
    while (mask != 0u) {
        mask &= (mask - 1u);
        ++count;
    }
    return count;
}

int firstValue(uint32_t mask)
{
    int value = 0;
    while ((mask & 1u) == 0u) {
        mask >>= 1;
        ++value;
    }
    return value;
}

} 

SudokuPreprocessor::Result SudokuPreprocessor::run(const Sudoku& sudoku)
{
    const int size = sudoku.size();
    if (size > 30) {
        throw std::invalid_argument("SudokuPreprocessor supports sizes up to 30.");
    }

    const int blockSize = static_cast<int>(std::sqrt(size));
    const uint32_t fullMask = ((1u << size) - 1u) << 1; 

    Result result;
    result.reducedBoard = Sudoku(size);

    std::vector<std::vector<uint32_t>> masks(
        size, std::vector<uint32_t>(size, fullMask)
        );

    bool changed = false;

    auto assign = [&](int row, int col, int value) -> bool {
        const int current = result.reducedBoard.valueAt(row, col);
        if (current != 0) {
            return current == value;
        }

        if ((masks[row][col] & bitFor(value)) == 0u) {
            return false;
        }

        result.reducedBoard.setValue(row, col, value);
        masks[row][col] = 0u;
        changed = true;

        const uint32_t clearBit = ~bitFor(value);

        for (int c = 0; c < size; ++c) {
            if (c == col) continue;
            if (result.reducedBoard.valueAt(row, c) == value) return false;
            if (result.reducedBoard.valueAt(row, c) == 0) {
                masks[row][c] &= clearBit;
                if (masks[row][c] == 0u) return false;
            }
        }

        for (int r = 0; r < size; ++r) {
            if (r == row) continue;
            if (result.reducedBoard.valueAt(r, col) == value) return false;
            if (result.reducedBoard.valueAt(r, col) == 0) {
                masks[r][col] &= clearBit;
                if (masks[r][col] == 0u) return false;
            }
        }

        const int startRow = (row / blockSize) * blockSize;
        const int startCol = (col / blockSize) * blockSize;

        for (int r = startRow; r < startRow + blockSize; ++r) {
            for (int c = startCol; c < startCol + blockSize; ++c) {
                if (r == row && c == col) continue;
                if (result.reducedBoard.valueAt(r, c) == value) return false;
                if (result.reducedBoard.valueAt(r, c) == 0) {
                    masks[r][c] &= clearBit;
                    if (masks[r][c] == 0u) return false;
                }
            }
        }

        return true;
    };

    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            const int value = sudoku.valueAt(r, c);
            if (value != 0) {
                if (!assign(r, c, value)) {
                    result.consistent = false;
                    return result;
                }
            }
        }
    }

    auto processHiddenSingles = [&](const std::vector<std::pair<int, int>>& unit) -> bool {
        for (int value = 1; value <= size; ++value) {
            bool placed = false;
            int count = 0;
            int targetRow = -1;
            int targetCol = -1;

            for (const auto& [r, c] : unit) {
                const int cellVal = result.reducedBoard.valueAt(r, c);
                if (cellVal == value) {
                    placed = true;
                    break;
                }
                if (cellVal == 0 && (masks[r][c] & bitFor(value)) != 0u) {
                    ++count;
                    targetRow = r;
                    targetCol = c;
                }
            }

            if (placed) continue;
            if (count == 0) return false;
            if (count == 1) {
                if (!assign(targetRow, targetCol, value)) {
                    return false;
                }
            }
        }
        return true;
    };

    auto eliminateBit = [&](int r, int c, int value) -> bool {
        if (result.reducedBoard.valueAt(r, c) != 0) {
            return true;
        }
        const uint32_t bit = bitFor(value);
        if ((masks[r][c] & bit) != 0u) {
            masks[r][c] &= ~bit;
            changed = true;
            if (masks[r][c] == 0u) {
                return false;
            }
        }
        return true;
    };

    do {
        changed = false;

        for (int r = 0; r < size; ++r) {
            for (int c = 0; c < size; ++c) {
                if (result.reducedBoard.valueAt(r, c) == 0 && countBits(masks[r][c]) == 1) {
                    if (!assign(r, c, firstValue(masks[r][c]))) {
                        result.consistent = false;
                        return result;
                    }
                }
            }
        }

        for (int r = 0; r < size; ++r) {
            std::vector<std::pair<int, int>> unit;
            unit.reserve(size);
            for (int c = 0; c < size; ++c) unit.push_back({r, c});
            if (!processHiddenSingles(unit)) {
                result.consistent = false;
                return result;
            }
        }

        for (int c = 0; c < size; ++c) {
            std::vector<std::pair<int, int>> unit;
            unit.reserve(size);
            for (int r = 0; r < size; ++r) unit.push_back({r, c});
            if (!processHiddenSingles(unit)) {
                result.consistent = false;
                return result;
            }
        }

        for (int br = 0; br < size; br += blockSize) {
            for (int bc = 0; bc < size; bc += blockSize) {
                std::vector<std::pair<int, int>> unit;
                unit.reserve(size);
                for (int r = br; r < br + blockSize; ++r) {
                    for (int c = bc; c < bc + blockSize; ++c) {
                        unit.push_back({r, c});
                    }
                }
                if (!processHiddenSingles(unit)) {
                    result.consistent = false;
                    return result;
                }
            }
        }

        if (changed) {
            continue;
        }

        for (int br = 0; br < size; br += blockSize) {
            for (int bc = 0; bc < size; bc += blockSize) {
                for (int value = 1; value <= size; ++value) {
                    int sameRow = -1;
                    int sameCol = -1;
                    bool multipleRows = false;
                    bool multipleCols = false;
                    int count = 0;

                    for (int r = br; r < br + blockSize; ++r) {
                        for (int c = bc; c < bc + blockSize; ++c) {
                            if (result.reducedBoard.valueAt(r, c) == 0 &&
                                (masks[r][c] & bitFor(value)) != 0u) {
                                ++count;
                                if (sameRow == -1) sameRow = r;
                                else if (sameRow != r) multipleRows = true;

                                if (sameCol == -1) sameCol = c;
                                else if (sameCol != c) multipleCols = true;
                            }
                        }
                    }

                    if (count < 2) continue;

                    if (!multipleRows) {
                        for (int c = 0; c < size; ++c) {
                            if (c >= bc && c < bc + blockSize) continue;
                            if (!eliminateBit(sameRow, c, value)) {
                                result.consistent = false;
                                return result;
                            }
                        }
                    }

                    if (!multipleCols) {
                        for (int r = 0; r < size; ++r) {
                            if (r >= br && r < br + blockSize) continue;
                            if (!eliminateBit(r, sameCol, value)) {
                                result.consistent = false;
                                return result;
                            }
                        }
                    }
                }
            }
        }

        for (int r = 0; r < size; ++r) {
            for (int value = 1; value <= size; ++value) {
                int targetBlockCol = -1;
                bool multipleBlocks = false;
                int count = 0;

                for (int c = 0; c < size; ++c) {
                    if (result.reducedBoard.valueAt(r, c) == 0 &&
                        (masks[r][c] & bitFor(value)) != 0u) {
                        ++count;
                        const int bc = (c / blockSize) * blockSize;
                        if (targetBlockCol == -1) targetBlockCol = bc;
                        else if (targetBlockCol != bc) multipleBlocks = true;
                    }
                }

                if (count >= 2 && !multipleBlocks) {
                    const int br = (r / blockSize) * blockSize;
                    for (int rr = br; rr < br + blockSize; ++rr) {
                        if (rr == r) continue;
                        for (int cc = targetBlockCol; cc < targetBlockCol + blockSize; ++cc) {
                            if (!eliminateBit(rr, cc, value)) {
                                result.consistent = false;
                                return result;
                            }
                        }
                    }
                }
            }
        }

        for (int c = 0; c < size; ++c) {
            for (int value = 1; value <= size; ++value) {
                int targetBlockRow = -1;
                bool multipleBlocks = false;
                int count = 0;

                for (int r = 0; r < size; ++r) {
                    if (result.reducedBoard.valueAt(r, c) == 0 &&
                        (masks[r][c] & bitFor(value)) != 0u) {
                        ++count;
                        const int br = (r / blockSize) * blockSize;
                        if (targetBlockRow == -1) targetBlockRow = br;
                        else if (targetBlockRow != br) multipleBlocks = true;
                    }
                }

                if (count >= 2 && !multipleBlocks) {
                    const int bc = (c / blockSize) * blockSize;
                    for (int rr = targetBlockRow; rr < targetBlockRow + blockSize; ++rr) {
                        for (int cc = bc; cc < bc + blockSize; ++cc) {
                            if (cc == c) continue;
                            if (!eliminateBit(rr, cc, value)) {
                                result.consistent = false;
                                return result;
                            }
                        }
                    }
                }
            }
        }
    } while (changed);

    struct Entry {
        int row;
        int col;
        std::vector<int> candidates;
    };

    std::vector<Entry> entries;
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (result.reducedBoard.valueAt(r, c) == 0) {
                std::vector<int> cands;
                for (int v = 1; v <= size; ++v) {
                    if ((masks[r][c] & bitFor(v)) != 0u) {
                        cands.push_back(v);
                    }
                }
                if (cands.empty()) {
                    result.consistent = false;
                    return result;
                }
                entries.push_back({r, c, std::move(cands)});
            }
        }
    }

    std::sort(entries.begin(), entries.end(),
              [](const Entry& a, const Entry& b) {
                  if (a.candidates.size() != b.candidates.size()) {
                      return a.candidates.size() < b.candidates.size();
                  }
                  if (a.row != b.row) {
                      return a.row < b.row;
                  }
                  return a.col < b.col;
              });

    result.unknownCells.reserve(entries.size());
    result.candidates.reserve(entries.size());

    for (auto& entry : entries) {
        result.unknownCells.push_back({entry.row, entry.col});
        result.candidates.push_back(std::move(entry.candidates));
    }

    return result;
}
