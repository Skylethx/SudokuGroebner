#include "MsolveRunner.h"
#include <QDir>
#include <QFileInfo>
#include <QtGlobal>

namespace {

QString toWslPath(const QString& windowsPath)
{
    const QString normalized = QDir::fromNativeSeparators(windowsPath);
    if (normalized.size() >= 3 && normalized[1] == ':' && normalized[2] == '/') {
        const QChar drive = normalized[0].toLower();
        return QString("/mnt/%1%2").arg(drive, normalized.mid(2));
    }
    return normalized;
}

} // namespace

MsolveRunner::MsolveRunner(QObject* parent) : QObject(parent)
{
    connect(&m_process, &QProcess::finished, this, &MsolveRunner::handleProcessFinished);
    connect(&m_process, &QProcess::errorOccurred, this, &MsolveRunner::handleProcessError);
}

bool MsolveRunner::isRunning() const { return m_stage != Stage::Idle; }

void MsolveRunner::solve(const QString& inputPath, const QString& outputPath, int threads)
{
    if (isRunning()) {
        emit finished(false, "A solver process is already running.", outputPath);
        return;
    }

    m_inputPath = QFileInfo(inputPath).absoluteFilePath();
    m_outputPath = QFileInfo(outputPath).absoluteFilePath();
    convertInputPath();
    convertOutputPath();
    m_standardOutput.clear();
    m_standardError.clear();
    m_threads = threads > 0 ? threads : 2;

    startSolver();
}

void MsolveRunner::convertInputPath()
{
#ifdef Q_OS_WIN
    m_linuxInputPath = toWslPath(m_inputPath);
#else
    m_linuxInputPath = m_inputPath;
#endif
}

void MsolveRunner::convertOutputPath()
{
#ifdef Q_OS_WIN
    m_linuxOutputPath = toWslPath(m_outputPath);
#else
    m_linuxOutputPath = m_outputPath;
#endif
}

void MsolveRunner::startSolver()
{
    m_stage = Stage::Solve;
    emit solvingStarted();

#ifdef Q_OS_WIN
    m_process.start(
        "wsl",
        {
            "msolve",
            "-f", m_linuxInputPath,
            "-o", m_linuxOutputPath,
            "-t", QString::number(m_threads),
            "-v", "1"
        }
    );
#else
    m_process.start(
        "msolve",
        {
            "-f", m_linuxInputPath,
            "-o", m_linuxOutputPath,
            "-t", QString::number(m_threads),
            "-v", "1"
        }
    );
#endif
}

void MsolveRunner::handleProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    const QString standardOutput = QString::fromLocal8Bit(m_process.readAllStandardOutput());
    const QString standardError = QString::fromLocal8Bit(m_process.readAllStandardError());

    if (m_stage == Stage::Solve) {
        m_standardOutput += standardOutput;
        m_standardError += standardError;

        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
            fail("msolve could not solve the system.\n\n" + m_standardError + "\n" + m_standardOutput);
            return;
        }

        QFileInfo resultFile(m_outputPath);
        if (!resultFile.exists() || resultFile.size() == 0) {
            fail("msolve finished, but the result file is missing or empty.\n\n" + m_standardOutput);
            return;
        }

        m_stage = Stage::Idle;
        emit finished(true, "Sudoku solved successfully.\n\n" + m_standardOutput, m_outputPath);
    }
}

void MsolveRunner::handleProcessError(QProcess::ProcessError error)
{
    if (error == QProcess::FailedToStart) {
        fail("Could not start msolve. Check that msolve is installed.");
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