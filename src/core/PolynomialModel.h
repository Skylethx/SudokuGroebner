#ifndef POLYNOMIALMODEL_H
#define POLYNOMIALMODEL_H

#include "Sudoku.h"
#include "SudokuPreprocessor.h"

#include <QString>
#include <QVector>
#include <string>
#include <vector>

class PolynomialModel
{
public:
    struct BinaryVariable
    {
        int cellIndex = -1;
        int row = -1;
        int col = -1;
        int value = 0;
    };

    explicit PolynomialModel(const Sudoku& sudoku);
    explicit PolynomialModel(const SudokuPreprocessor::Result& preprocessed);

    int variableCount() const;
    const std::vector<BinaryVariable>& variables() const;
    std::vector<std::string> equations() const;

    bool decodeSolution(
        const QVector<int>& rawBinaryValues,
        QVector<int>& fullBoard,
        QString* errorMessage = nullptr
    ) const;

private:
    SudokuPreprocessor::Result m_prep;
    std::vector<BinaryVariable> m_vars;
    std::vector<std::vector<int>> m_cellValueToVar;

    void buildVariableIndex();
    static std::string variableName(int varIndex);

    std::vector<std::string> booleanEquations() const;
    std::vector<std::string> cellEquations() const;
    std::vector<std::string> unitEquations() const;
};

#endif // POLYNOMIALMODEL_H
