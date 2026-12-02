
#ifndef MSOLVERUNNER_H
#define MSOLVERUNNER_H

#include <QObject>
#include <QProcess>
#include <QString>

class MsolveRunner : public QObject
{
    Q_OBJECT

public:
    explicit MsolveRunner(QObject* parent = nullptr);

    void solve(const QString& inputPath,
               const QString& outputPath,
               int threads = 2);

    bool isRunning() const;

signals:
    void solvingStarted();
    void finished(bool success,
                  const QString& message,
                  const QString& outputPath);

private slots:
    void handleProcessFinished(int exitCode,
                               QProcess::ExitStatus exitStatus);

    void handleProcessError(QProcess::ProcessError error);

private:
    enum class Stage {
        Idle,
        ConvertInputPath,
        ConvertOutputPath,
        Solve
    };

    QProcess m_process;
    Stage m_stage = Stage::Idle;

    QString m_inputPath;
    QString m_outputPath;
    QString m_linuxInputPath;
    QString m_linuxOutputPath;

    int m_threads = 2;

    QString m_standardOutput;
    QString m_standardError;

    void convertInputPath();
    void convertOutputPath();
    void startSolver();

    void fail(const QString& message);
};

#endif
