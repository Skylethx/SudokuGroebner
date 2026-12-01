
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

    mainLayout->addWidget(m_board, 0, Qt::AlignCenter);

    auto* buttonLayout = new QHBoxLayout();

    auto* validateButton = new QPushButton("Validar");
    auto* clearButton = new QPushButton("Limpiar");
    auto* solveButton = new QPushButton("Resolver");

    buttonLayout->addWidget(solveButton);

    buttonLayout->addWidget(validateButton);
    buttonLayout->addWidget(clearButton);

    mainLayout->addLayout(buttonLayout);

    auto* solutionLayout = new QHBoxLayout();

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

    connect(validateButton, &QPushButton::clicked,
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


    connect(clearButton, &QPushButton::clicked,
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


    connect(solveButton, &QPushButton::clicked,
            this, [this]() {

                m_solutions.clear();
                m_currentSolutionIndex = -1;
                updateSolutionNavigation();

                if (m_msolveRunner->isRunning()) {
                    return;
                }

                QString inputPath =
                    QDir::current().filePath("shidoku.ms");

                QString outputPath =
                    QDir::current().filePath("shidoku-result.ms");

                MsolveExporter exporter(m_sudoku);

                std::string error;

                if (!exporter.writeInputFile(
                        inputPath.toStdString(), &error)) {

                    QMessageBox::critical(
                        this,
                        "Export error",
                        QString::fromStdString(error)
                        );

                    return;
                }

                m_board->captureClues();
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

MainWindow::~MainWindow()
{
    delete m_board;
    delete ui;
}
