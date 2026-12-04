#include "MsolveExporter.h"

#include "PolynomialModel.h"

#include <fstream>

MsolveExporter::MsolveExporter(const Sudoku& sudoku)
    : m_prep(SudokuPreprocessor::run(sudoku))
{
}

MsolveExporter::MsolveExporter(const SudokuPreprocessor::Result& preprocessed)
    : m_prep(preprocessed)
{
}

std::string MsolveExporter::variablesLine(int totalVariables)
{
    std::string variables;

    for (int i = 1; i <= totalVariables; ++i) {
        if (i > 1) {
            variables += ",";
        }
        variables += "x" + std::to_string(i);
    }

    return variables;
}

bool MsolveExporter::writeInputFile(
    const std::string& filePath,
    std::string* errorMessage
) const
{
    if (!m_prep.consistent) {
        if (errorMessage != nullptr) {
            *errorMessage = "The Sudoku system is inconsistent.";
        }
        return false;
    }

    if (m_prep.unknownCells.empty()) {
        if (errorMessage != nullptr) {
            *errorMessage = "There are no unknown variables to export.";
        }
        return false;
    }

    PolynomialModel model(m_prep);
    const int totalVariables = model.variableCount();
    const std::vector<std::string> equations = model.equations();

    if (totalVariables <= 0 || equations.empty()) {
        if (errorMessage != nullptr) {
            *errorMessage = "The polynomial model generated no variables.";
        }
        return false;
    }

    std::ofstream file(filePath, std::ios::out | std::ios::trunc);

    if (!file.is_open()) {
        if (errorMessage != nullptr) {
            *errorMessage = "Could not open the output file.";
        }
        return false;
    }

    file << variablesLine(totalVariables) << '\n';
    file << "0" << '\n';

    for (std::size_t i = 0; i < equations.size(); ++i) {
        file << equations[i];

        if (i + 1 < equations.size()) {
            file << ",\n";
        } else {
            file << '\n';
        }
    }

    if (!file.good()) {
        if (errorMessage != nullptr) {
            *errorMessage = "An error occurred while writing the input file.";
        }
        return false;
    }

    file.close();
    return true;
}
