#ifndef MSOLVEEXPORTER_H
#define MSOLVEEXPORTER_H

#include "Sudoku.h"
#include "SudokuPreprocessor.h"

#include <string>

class MsolveExporter
{
public:
    explicit MsolveExporter(const Sudoku& sudoku);
    explicit MsolveExporter(const SudokuPreprocessor::Result& preprocessed);

    bool writeInputFile(
        const std::string& filePath,
        std::string* errorMessage = nullptr
    ) const;

private:
    SudokuPreprocessor::Result m_prep;

    static std::string variablesLine(int totalVariables);
};

#endif // MSOLVEEXPORTER_H
