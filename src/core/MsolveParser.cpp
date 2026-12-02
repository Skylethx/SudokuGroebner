
#include "MsolveParser.h"

#include <QFile>
#include <QTextStream>
#include <QStringList>

namespace {

struct Node
{
    bool isList = false;
    QString value;
    QVector<Node> elements;
};

class ResultReader
{
public:
    explicit ResultReader(const QString& input)
        : m_input(input)
    {
    }

    bool parse(Node& result)
    {
        skipWhitespace();

        if (!parseNode(result))
            return false;

        skipWhitespace();

        // msolve puede terminar el resultado con ':'.
        if (m_position < m_input.size()
            && m_input[m_position] == ':') {
            ++m_position;
        }

        skipWhitespace();

        return m_position == m_input.size();
    }

private:
    const QString& m_input;
    qsizetype m_position = 0;

    void skipWhitespace()
    {
        while (m_position < m_input.size()
               && m_input[m_position].isSpace()) {
            ++m_position;
        }
    }

    bool parseNode(Node& node)
    {
        skipWhitespace();

        if (m_position >= m_input.size())
            return false;

        if (m_input[m_position] == '[')
            return parseList(node);

        return parseValue(node);
    }

    bool parseList(Node& node)
    {
        node.isList = true;
        ++m_position;

        skipWhitespace();

        if (m_position < m_input.size()
            && m_input[m_position] == ']') {
            ++m_position;
            return true;
        }

        while (m_position < m_input.size()) {
            Node element;

            if (!parseNode(element))
                return false;

            node.elements.push_back(element);

            skipWhitespace();

            if (m_position >= m_input.size())
                return false;

            if (m_input[m_position] == ']') {
                ++m_position;
                return true;
            }

            if (m_input[m_position] != ',')
                return false;

            ++m_position;
        }

        return false;
    }

    bool parseValue(Node& node)
    {
        qsizetype start = m_position;

        while (m_position < m_input.size()
               && m_input[m_position] != ','
               && m_input[m_position] != ']') {
            ++m_position;
        }

        node.isList = false;
        node.value = m_input.mid(
                                start,
                                m_position - start
                                ).trimmed();

        return !node.value.isEmpty();
    }
};

bool parseInteger(const Node& node, int& value)
{
    if (node.isList)
        return false;

    bool ok = false;
    value = node.value.toInt(&ok);

    return ok;
}

#include <cmath>
bool parseDyadicOrInt(const Node& node, double& outValue)
{
    if (node.isList) return false;
    const QString text = node.value.trimmed();
    const qsizetype slashPos = text.indexOf("/");
    if (slashPos == -1) {
        bool ok = false;
        long long val = text.toLongLong(&ok);
        if (!ok) return false;
        outValue = static_cast<double>(val);
        return true;
    }
    const QString numStr = text.left(slashPos).trimmed();
    const QString denStr = text.mid(slashPos + 1).trimmed();
    if (!denStr.startsWith("2^")) return false;
    bool okNum = false, okExp = false;
    double num = numStr.toDouble(&okNum);
    int exp = denStr.mid(2).toInt(&okExp);
    if (!okNum || !okExp) return false;
    outValue = std::ldexp(num, -exp);
    return true;
}

bool parseCoordinate(const Node& node, int& value)
{
    if (!node.isList || node.elements.size() != 2) return false;
    double lower = 0.0, upper = 0.0;
    if (!parseDyadicOrInt(node.elements[0], lower) || !parseDyadicOrInt(node.elements[1], upper)) return false;
    const double mid = 0.5 * (lower + upper);
    const long long rounded = std::llround(mid);
    if (std::abs(mid - static_cast<double>(rounded)) > 1e-3) return false;
    value = static_cast<int>(rounded);
    return true;
}

void setError(QString* errorMessage, const QString& message)
{
    if (errorMessage)
        *errorMessage = message;
}

bool parseEncodedSolution(
    const Node& encodedSolution,
    int expectedVariables,
    QVector<int>& solution)
{
    if (!encodedSolution.isList
        || encodedSolution.elements.size() != expectedVariables) {
        return false;
    }

    solution.clear();
    solution.reserve(expectedVariables);

    for (const Node& coordinate : encodedSolution.elements) {
        int value = 0;

        if (!parseCoordinate(coordinate, value)) {
            solution.clear();
            return false;
        }

        solution.push_back(value);
    }

    return true;
}

} // namespace

bool MsolveParser::parseSolutions(
    const QString& filePath,
    int expectedVariables,
    QVector<QVector<int>>& solutions,
    QString* errorMessage)
{
    solutions.clear();

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setError(errorMessage,
                 "Could not open the msolve result file.");
        return false;
    }

    QTextStream stream(&file);
    QString content = stream.readAll();

    Node root;
    ResultReader reader(content);

    if (!reader.parse(root) || !root.isList
        || root.elements.isEmpty()) {
        setError(errorMessage,
                 "The msolve result has an invalid format.");
        return false;
    }

    int dimension = 0;

    if (!parseInteger(root.elements[0], dimension)) {
        setError(errorMessage,
                 "Could not read the solution dimension.");
        return false;
    }

    if (dimension == -1) {
        return true;
    }

    if (dimension > 0) {
        setError(errorMessage,
                 "The polynomial system has infinitely many solutions.");
        return false;
    }

    if (dimension != 0 || root.elements.size() < 2
        || !root.elements[1].isList) {
        setError(errorMessage,
                 "Unexpected msolve result structure.");
        return false;
    }

    const Node& realSolutions = root.elements[1];

    if (realSolutions.elements.isEmpty()) {
        setError(errorMessage,
                 "The result does not contain a solution count.");
        return false;
    }

    int resultMetadata = 0;

    if (!parseInteger(realSolutions.elements[0], resultMetadata)
        || resultMetadata < 0) {
        setError(errorMessage,
                 "Invalid msolve result metadata.");
        return false;
    }

    if (realSolutions.elements.size() != 2
        || !realSolutions.elements[1].isList) {
        setError(errorMessage,
                 "Unexpected msolve solution collection.");
        return false;
    }

    const Node& solutionCollection = realSolutions.elements[1];

    if (solutionCollection.elements.isEmpty()) {
        return true;
    }

    // In case the collection itself is a single encoded solution.
    QVector<int> directSolution;
    if (parseEncodedSolution(
            solutionCollection,
            expectedVariables,
            directSolution)) {
        solutions.push_back(directSolution);
        return true;
    }

    for (const Node& solutionEntry : solutionCollection.elements) {

        if (!solutionEntry.isList) {
            setError(errorMessage,
                     "An invalid solution list was found.");
            solutions.clear();
            return false;
        }

        QVector<int> singleSolution;

        // A list containing coordinate pairs directly represents one solution.
        if (parseEncodedSolution(
                solutionEntry,
                expectedVariables,
                singleSolution)) {
            solutions.push_back(singleSolution);
            continue;
        }

        // Otherwise, the list contains multiple solutions.
        for (const Node& encodedSolution : solutionEntry.elements) {

            QVector<int> solution;

            if (!parseEncodedSolution(
                    encodedSolution,
                    expectedVariables,
                    solution)) {
                setError(errorMessage,
                         "A solution has an unexpected structure.");
                solutions.clear();
                return false;
            }

            solutions.push_back(solution);
        }
    }

    return true;
}
