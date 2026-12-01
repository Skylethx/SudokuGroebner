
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

bool parseCoordinate(const Node& node, int& value)
{
    if (!node.isList || node.elements.size() != 2)
        return false;

    int lower = 0;
    int upper = 0;

    if (!parseInteger(node.elements[0], lower)
        || !parseInteger(node.elements[1], upper)) {
        return false;
    }

    if (lower != upper)
        return false;

    value = lower;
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

    const int solutionCount = solutionCollection.elements.size();

    int listCount = 0;

    if (!parseInteger(realSolutions.elements[0], listCount)
        || listCount < 0) {
        setError(errorMessage,
                 "Invalid number of solution lists.");
        return false;
    }

    if (realSolutions.elements.size() != listCount + 1) {
        setError(errorMessage,
                 "The number of solution lists does not match the result.");
        return false;
    }

    for (int i = 0; i < listCount; ++i) {

        const Node& solutionList = realSolutions.elements[i + 1];

        if (!solutionList.isList) {
            setError(errorMessage,
                     "An invalid solution list was found.");
            solutions.clear();
            return false;
        }

        QVector<int> singleSolution;

        // A list containing coordinate pairs directly represents one solution.
        if (parseEncodedSolution(
                solutionList,
                expectedVariables,
                singleSolution)) {

            solutions.push_back(singleSolution);
            continue;
        }

        // Otherwise, the list contains multiple solutions.
        for (const Node& encodedSolution : solutionList.elements) {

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