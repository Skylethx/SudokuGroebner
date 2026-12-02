
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "src/ui/SudokuBoard.h"
#include "src/core/SudokuValidator.h"
#include "src/core/MsolveRunner.h"
#include "src/core/MsolveExporter.h"
#include "src/core/MsolveParser.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QDebug>
#include <string>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QTimer>
#include <QElapsedTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_sudoku(4),
    m_board(nullptr)
{
    ui->setupUi(this);
    m_msolveRunner = new MsolveRunner(this);

    auto* mainLayout = new QVBoxLayout(ui->centralwidget);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    m_board = new SudokuBoard(
        m_sudoku,
        ui->centralwidget
        );

    mainLayout->addWidget(m_board);

    auto* buttonLayout = new QHBoxLayout();

    m_validateButton = new QPushButton("Validar");
    m_clearButton = new QPushButton("Limpiar");
    m_solveButton = new QPushButton("Resolver");

    buttonLayout->addWidget(m_solveButton);
    buttonLayout->addWidget(m_validateButton);
    buttonLayout->addWidget(m_clearButton);

    mainLayout->addLayout(buttonLayout);

    auto* solutionLayout = new QHBoxLayout();

    // Execution status and elapsed time.
    auto* statusLayout = new QHBoxLayout();

    m_statusLabel = new QLabel("Ready");
    m_timeLabel = new QLabel("msolve time: —");

    m_statusLabel->setAlignment(Qt::AlignLeft);
    m_timeLabel->setAlignment(Qt::AlignRight);

    statusLayout->addWidget(m_statusLabel, 1);
    statusLayout->addWidget(m_timeLabel);

    mainLayout->addLayout(statusLayout);

    // Timer for periodically updating the displayed elapsed time.
    m_elapsedUpdateTimer = new QTimer(this);
    m_elapsedUpdateTimer->setInterval(100);

    connect(m_elapsedUpdateTimer, &QTimer::timeout,
            this, &MainWindow::updateElapsedTime);

    m_previousSolutionButton =
        new QPushButton("Anterior");

    m_nextSolutionButton =
        new QPushButton("Siguiente");

    m_solutionLabel =
        new QLabel("Sin solución calculada");

    m_solutionLabel->setAlignment(Qt::AlignCenter);

    solutionLayout->addWidget(m_previousSolutionButton);
    solutionLayout->addWidget(m_solutionLabel, 1);
    solutionLayout->addWidget(m_nextSolutionButton);

    mainLayout->addLayout(solutionLayout);

    m_previousSolutionButton->setEnabled(false);
    m_nextSolutionButton->setEnabled(false);

    connect(m_msolveRunner,
            &MsolveRunner::solvingStarted,
            this,
            [this]() {
                m_solverElapsedTimer.start();

                m_statusLabel->setText("Resolving with msolve...");
                m_elapsedUpdateTimer->start();
            });

    connect(m_validateButton, &QPushButton::clicked,
            this, [this]() {
                auto conflicts = SudokuValidator::getConflicts(m_sudoku);

                bool hasConflicts = false;

                for (const auto& row : conflicts) {
                    for (bool conflict : row) {
                        if (conflict) {
                            hasConflicts = true;
                            break;
                        }
                    }

                    if (hasConflicts)
                        break;
                }

                m_board->setConflicts(conflicts);

                if (hasConflicts) {
                    QMessageBox::warning(
                        this,
                        "Validación",
                        "El tablero contiene conflictos. "
                        "Las casillas problemáticas están resaltadas."
                        );
                } else {
                    QMessageBox::information(
                        this,
                        "Validación",
                        "El tablero no presenta conflictos."
                        );
                }
            });


    connect(m_clearButton, &QPushButton::clicked,
            this, [this]() {

                if (m_msolveRunner->isRunning())
                    return;

                m_sudoku.clear();

                m_board->clearClues();
                m_board->setConflicts({});
                m_solutions.clear();
                m_currentSolutionIndex = -1;
                updateSolutionNavigation();
            });



    connect(m_solveButton, &QPushButton::clicked,
            this, [this]() {

                if (m_msolveRunner->isRunning()) {
                    return;
                }

                // 1. Validate the Sudoku before exporting it.
                auto conflicts =
                    SudokuValidator::getConflicts(m_sudoku);

                bool hasConflicts = false;

                for (const auto& row : conflicts) {
                    for (bool conflict : row) {
                        if (conflict) {
                            hasConflicts = true;
                            break;
                        }
                    }

                    if (hasConflicts)
                        break;
                }

                // 2. Highlight conflicting cells.
                m_board->setConflicts(conflicts);

                // 3. Stop execution if the board is invalid.
                if (hasConflicts) {
                    m_solutions.clear();
                    m_currentSolutionIndex = -1;
                    updateSolutionNavigation();

                    QMessageBox::warning(
                        this,
                        "Invalid Sudoku",
                        "The board contains conflicts.\n\n"
                        "Please correct the highlighted cells "
                        "before solving."
                        );

                    return;
                }

                // Lock the interface while preparing and solving.
                setSolverUiLocked(true);

                m_solverElapsedTimer.invalidate();
                m_timeLabel->setText("msolve time: —");
                m_statusLabel->setText("Generating polynomial system...");

                // 4. Reset previous solutions.
                m_solutions.clear();
                m_currentSolutionIndex = -1;
                updateSolutionNavigation();

                // 5. Prepare input and output paths.
                QString inputPath =
                    QDir::current().filePath("shidoku.ms");

                QString outputPath =
                    QDir::current().filePath("shidoku-result.ms");

                // 6. Export the polynomial system.
                MsolveExporter exporter(m_sudoku);

                std::string error;

                if (!exporter.writeInputFile(
                        inputPath.toStdString(), &error)) {

                    QMessageBox::critical(
                        this,
                        "Export error",
                        QString::fromStdString(error)
                        );

                    setSolverUiLocked(false);
                    m_statusLabel->setText("Export failed");
                    return;
                }

                // 7. Capture clues only after successful validation.
                m_board->captureClues();

                // 8. Execute msolve using WSL.
                m_statusLabel->setText("Preparing WSL execution...");
                m_msolveRunner->solve(
                    inputPath,
                    outputPath,
                    2
                    );
            });

    connect(m_msolveRunner,
            &MsolveRunner::finished,
            this,
            [this](bool success,
                   const QString& message,
                   const QString& outputPath) {

                // Restore the interface.
                m_elapsedUpdateTimer->stop();
                setSolverUiLocked(false);

                // Save the final solver time.
                if (m_solverElapsedTimer.isValid()) {
                    updateElapsedTime();
                } else {
                    m_timeLabel->setText("msolve time: not started");
                }

                m_statusLabel->setText(
                    success ? "msolve finished; processing results..."
                            : "Execution failed"
                    );

                if (!success) {
                    QMessageBox::critical(
                        this,
                        "Solver error",
                        message
                        );
                    return;
                }

                QVector<QVector<int>> solutions;
                QString parseError;

                const int size = m_sudoku.size();
                const int expectedVariables = size * size;

                if (!MsolveParser::parseSolutions(
                        outputPath,
                        expectedVariables,
                        solutions,
                        &parseError)) {

                    QMessageBox::critical(
                        this,
                        "Result parsing error",
                        parseError
                        );
                    m_statusLabel->setText("Result parsing failed");
                    return;
                }

                if (solutions.isEmpty()) {
                    m_solutions.clear();
                    m_currentSolutionIndex = -1;
                    updateSolutionNavigation();

                    QMessageBox::information(
                        this,
                        "No solution",
                        "msolve did not find any real solutions."
                        );
                    m_statusLabel->setText("Finished: no solutions found");
                    return;
                }

                // Validate all returned solutions.
                for (const QVector<int>& solution : solutions) {

                    if (solution.size() != expectedVariables) {
                        QMessageBox::critical(
                            this,
                            "Invalid solution",
                            "The solver returned a solution with an unexpected number of variables."
                            );
                        m_statusLabel->setText("Invalid solver result");
                        return;
                    }

                    for (int value : solution) {
                        if (value < 1 || value > size) {
                            QMessageBox::critical(
                                this,
                                "Invalid solution",
                                "The solver returned a value outside the Sudoku range."
                                );
                            return;
                        }
                    }
                }

                m_solutions = solutions;
                m_currentSolutionIndex = 0;

                displayCurrentSolution();

                m_statusLabel->setText(
                    QString("Finished: %1 solution(s) found")
                        .arg(m_solutions.size())
                    );

                QString resultMessage;

                if (m_solutions.size() == 1) {
                    resultMessage = "Sudoku solved successfully.\n\n"
                                    "Only one solution was found.";
                } else {
                    resultMessage =
                        "Sudoku solved successfully.\n\n"
                        "Number of solutions found: "
                        + QString::number(m_solutions.size())
                        + "\nYou can navigate between solutions using the buttons.";
                }

                QMessageBox::information(
                    this,
                    "Sudoku solved",
                    resultMessage
                    );
            });
    connect(m_previousSolutionButton,
            &QPushButton::clicked,
            this,
            [this]() {
                if (m_currentSolutionIndex > 0) {
                    --m_currentSolutionIndex;
                    displayCurrentSolution();
                }
            });

    connect(m_nextSolutionButton,
            &QPushButton::clicked,
            this,
            [this]() {
                if (m_currentSolutionIndex + 1 < m_solutions.size()) {
                    ++m_currentSolutionIndex;
                    displayCurrentSolution();
                }
            });
    resize(600, 650);
}


void MainWindow::displayCurrentSolution()
{
    if (m_currentSolutionIndex < 0 ||
        m_currentSolutionIndex >= m_solutions.size()) {
        return;
    }

    const QVector<int>& solution =
        m_solutions[m_currentSolutionIndex];

    const int size = m_sudoku.size();

    if (solution.size() != size * size) {
        return;
    }

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {

            const int index = row * size + col;

            m_sudoku.setValue(
                row,
                col,
                solution[index]
                );
        }
    }

    m_board->setConflicts({});
    m_board->refresh();

    updateSolutionNavigation();
}


void MainWindow::updateSolutionNavigation()
{
    const int totalSolutions = m_solutions.size();

    const bool hasMultipleSolutions = totalSolutions > 1;

    m_previousSolutionButton->setEnabled(
        hasMultipleSolutions &&
        m_currentSolutionIndex > 0
        );

    m_nextSolutionButton->setEnabled(
        hasMultipleSolutions &&
        m_currentSolutionIndex < totalSolutions - 1
        );

    if (totalSolutions == 0) {
        m_solutionLabel->setText("No solution calculated");
        return;
    }

    m_solutionLabel->setText(
        QString("Solution %1 of %2")
            .arg(m_currentSolutionIndex + 1)
            .arg(totalSolutions)
        );
}

void MainWindow::setSolverUiLocked(bool locked)
{
    m_board->setEnabled(!locked);

    m_solveButton->setEnabled(!locked);
    m_validateButton->setEnabled(!locked);
    m_clearButton->setEnabled(!locked);

    m_previousSolutionButton->setEnabled(false);
    m_nextSolutionButton->setEnabled(false);

    if (!locked) {
        updateSolutionNavigation();
    }
}


void MainWindow::updateElapsedTime()
{
    if (!m_solverElapsedTimer.isValid())
        return;

    const qint64 elapsedMilliseconds =
        m_solverElapsedTimer.elapsed();

    const double elapsedSeconds =
        elapsedMilliseconds / 1000.0;

    m_timeLabel->setText(
        QString("msolve time: %1 s")
            .arg(elapsedSeconds, 0, 'f', 3)
        );
}

MainWindow::~MainWindow()
{
    delete m_board;
    delete ui;
}
