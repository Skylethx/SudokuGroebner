
#include "MsolveExporter.h"

#include "PolynomialModel.h"

#include <fstream>

MsolveExporter::MsolveExporter(const Sudoku& sudoku)
    : m_sudoku(sudoku)
{
}

std::string MsolveExporter::variablesLine() const
{
    std::string variables;

    const int totalVariables = m_sudoku.size() * m_sudoku.size();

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
    std::ofstream file(filePath, std::ios::out | std::ios::trunc);

    if (!file.is_open()) {
        if (errorMessage != nullptr) {
            *errorMessage = "Could not open the output file.";
        }

        return false;
    }

    PolynomialModel model(m_sudoku);
    const std::vector<std::string> equations = model.equations();

    file << variablesLine() << '\n';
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