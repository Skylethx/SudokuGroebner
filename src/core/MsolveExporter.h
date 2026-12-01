#ifndef MSOLVEEXPORTER_H
#define MSOLVEEXPORTER_H

#include "Sudoku.h"

#include <string>

class MsolveExporter
{
public:
    explicit MsolveExporter(const Sudoku& sudoku);

    bool writeInputFile(
        const std::string& filePath,
        std::string* errorMessage = nullptr
        ) const;

private:
    const Sudoku& m_sudoku;

    std::string variablesLine() const;
};

#endif // MSOLVEEXPORTER_H