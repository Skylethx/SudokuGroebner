
#include "MsolveRunner.h"

#include <QFileInfo>

MsolveRunner::MsolveRunner(QObject* parent)
    : QObject(parent)
{
    connect(&m_process,
            &QProcess::finished,
            this,
            &MsolveRunner::handleProcessFinished);

    connect(&m_process,
            &QProcess::errorOccurred,
            this,
            &MsolveRunner::handleProcessError);
}

bool MsolveRunner::isRunning() const
{
    return m_stage != Stage::Idle;
}

void MsolveRunner::solve(const QString& inputPath,
                         const QString& outputPath,
                         int threads)
{
    if (isRunning()) {
        emit finished(false,
                      "A solver process is already running.",
                      outputPath);
        return;
    }

    m_inputPath = QFileInfo(inputPath).absoluteFilePath();
    m_outputPath = QFileInfo(outputPath).absoluteFilePath();

    m_linuxInputPath.clear();
    m_linuxOutputPath.clear();

    m_standardOutput.clear();
    m_standardError.clear();

    m_threads = threads > 0 ? threads : 2;

    convertInputPath();
}

void MsolveRunner::convertInputPath()
{
    m_stage = Stage::ConvertInputPath;

    m_process.start(
        "wsl.exe",
        {
            "--exec",
            "wslpath",
            "-a",
            m_inputPath
        }
        );
}

void MsolveRunner::convertOutputPath()
{
    m_stage = Stage::ConvertOutputPath;

    m_process.start(
        "wsl.exe",
        {
            "--exec",
            "wslpath",
            "-a",
            m_outputPath
        }
        );
}

void MsolveRunner::startSolver()
{
    m_stage = Stage::Solve;

    emit solvingStarted();

    m_process.start(
        "wsl.exe",
        {
            "--exec",
            "msolve",
            "-f",
            m_linuxInputPath,
            "-o",
            m_linuxOutputPath,
            "-t",
            QString::number(m_threads),
            "-v",
            "1"
        }
        );
}

void MsolveRunner::handleProcessFinished(
    int exitCode,
    QProcess::ExitStatus exitStatus)
{
    const QString standardOutput =
        QString::fromLocal8Bit(m_process.readAllStandardOutput());

    const QString standardError =
        QString::fromLocal8Bit(m_process.readAllStandardError());

    if (m_stage == Stage::ConvertInputPath) {
        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
            fail("Could not convert the input path to WSL format.\n"
                 + standardError);
            return;
        }

        m_linuxInputPath = standardOutput.trimmed();

        if (m_linuxInputPath.isEmpty()) {
            fail("WSL returned an empty input path.");
            return;
        }

        convertOutputPath();
        return;
    }

    if (m_stage == Stage::ConvertOutputPath) {
        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
            fail("Could not convert the output path to WSL format.\n"
                 + standardError);
            return;
        }

        m_linuxOutputPath = standardOutput.trimmed();

        if (m_linuxOutputPath.isEmpty()) {
            fail("WSL returned an empty output path.");
            return;
        }

        startSolver();
        return;
    }

    if (m_stage == Stage::Solve) {
        m_standardOutput += standardOutput;
        m_standardError += standardError;

        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
            fail("msolve could not solve the system.\n\n"
                 + m_standardError + "\n" + m_standardOutput);
            return;
        }

        QFileInfo resultFile(m_outputPath);

        if (!resultFile.exists() || resultFile.size() == 0) {
            fail("msolve finished, but the result file is missing or empty.\n\n"
                 + m_standardOutput);
            return;
        }

        m_stage = Stage::Idle;

        emit finished(
            true,
            "Sudoku solved successfully.\n\n"
                + m_standardOutput,
            m_outputPath
            );
    }
}

void MsolveRunner::handleProcessError(
    QProcess::ProcessError error)
{
    if (error == QProcess::FailedToStart) {
        fail("Could not start the WSL process. "
             "Check that wsl.exe is available.");
    }
}

void MsolveRunner::fail(const QString& message)
{
    m_stage = Stage::Idle;

    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished();
    }

    emit finished(false, message, m_outputPath);
}
