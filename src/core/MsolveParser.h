
#ifndef MSOLVEPARSER_H
#define MSOLVEPARSER_H

#include <QString>
#include <QVector>

class MsolveParser
{
public:
    static bool parseSolutions(
        const QString& filePath,
        int expectedVariables,
        QVector<QVector<int>>& solutions,
        QString* errorMessage = nullptr
        );
};

#endif