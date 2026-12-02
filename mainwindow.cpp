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
#include <QComboBox>
#include <QMessageBox>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QPixmap>
#include <QFrame>
#include <QTimer>
#include <QElapsedTimer>
#include <QThread>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {

Sudoku buildRandomSolvableSudoku(int size)
{
    const int blockSize = static_cast<int>(std::sqrt(size));

    std::random_device rd;
    std::mt19937 rng(rd());

    // 1. Permutaciones aleatorias de símbolos, bandas, filas, stacks y columnas.
    std::vector<int> symbols(size);
    std::iota(symbols.begin(), symbols.end(), 1);
    std::shuffle(symbols.begin(), symbols.end(), rng);

    std::vector<int> rowBands(blockSize);
    std::iota(rowBands.begin(), rowBands.end(), 0);
    std::shuffle(rowBands.begin(), rowBands.end(), rng);

    std::vector<std::vector<int>> rowsInBand(
        blockSize, std::vector<int>(blockSize)
        );
    for (int b = 0; b < blockSize; ++b) {
        std::iota(rowsInBand[b].begin(), rowsInBand[b].end(), 0);
        std::shuffle(rowsInBand[b].begin(), rowsInBand[b].end(), rng);
    }

    std::vector<int> colStacks(blockSize);
    std::iota(colStacks.begin(), colStacks.end(), 0);
    std::shuffle(colStacks.begin(), colStacks.end(), rng);

    std::vector<std::vector<int>> colsInStack(
        blockSize, std::vector<int>(blockSize)
        );
    for (int s = 0; s < blockSize; ++s) {
        std::iota(colsInStack[s].begin(), colsInStack[s].end(), 0);
        std::shuffle(colsInStack[s].begin(), colsInStack[s].end(), rng);
    }

    const bool transpose = std::uniform_int_distribution<int>(0, 1)(rng) == 1;

    // 2. Construir tablero completo 100% válido.
    Sudoku board(size);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            const int origR =
                rowBands[r / blockSize] * blockSize + rowsInBand[r / blockSize][r % blockSize];
            const int origC =
                colStacks[c / blockSize] * blockSize + colsInStack[c / blockSize][c % blockSize];

            const int baseDigit = (origR * blockSize + origR / blockSize + origC) % size;
            const int value = symbols[baseDigit];

            if (transpose) {
                board.setValue(c, r, value);
            } else {
                board.setValue(r, c, value);
            }
        }
    }

    // 3. Vaciar celdas al azar dejando entre 16 y 20 incógnitas para msolve (en 9x9).
    std::vector<std::pair<int, int>> coords;
    coords.reserve(size * size);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            coords.push_back({r, c});
        }
    }
    std::shuffle(coords.begin(), coords.end(), rng);

    const int maxAlgebraicVars = (size == 9) ? 20 : 6;
    const int minClues = (size == 9) ? 22 : 4;
    int currentClues = size * size;

    for (const auto& [r, c] : coords) {
        if (currentClues <= minClues) {
            break;
        }

        const int backup = board.valueAt(r, c);
        board.setValue(r, c, 0);

        const auto prep = SudokuPreprocessor::run(board);
        if (static_cast<int>(prep.unknownCells.size()) > maxAlgebraicVars) {
            board.setValue(r, c, backup);
        } else {
            --currentClues;
        }
    }

    return board;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_sudoku(9),
    m_board(nullptr)
{
    ui->setupUi(this);
    setWindowTitle("Sudoku Gröbner Solver — UNAL");
    setStyleSheet(
        "QMainWindow, QWidget#centralwidget { background-color:#11141B; color:#F1F5F9; }"
        "QFrame#headerCard, QFrame#statusCard { background-color:#181D27; border:1px solid #262E3D; border-radius:12px; }"
        "QComboBox { background-color:#212836; color:#F8FAFC; border:1px solid #334155; border-radius:8px; padding:6px 12px; font-weight:600; }"
        "QComboBox:hover { border-color:#10B981; }"
        "QPushButton { background-color:#212836; color:#E2E8F0; border:1px solid #334155; border-radius:8px; padding:9px 14px; font-weight:600; }"
        "QPushButton:hover { background-color:#2A3344; border-color:#475569; }"
        "QPushButton:disabled { background-color:#161A23; color:#475569; border-color:#1E2430; }"
        "QPushButton#primarySolveBtn { background-color:#10B981; color:#052E16; border:1px solid #34D399; font-weight:800; }"
        "QPushButton#primarySolveBtn:hover { background-color:#34D399; }"
    );

    m_msolveRunner = new MsolveRunner(this);

    m_mainLayout = new QVBoxLayout(ui->centralwidget);
    m_mainLayout->setContentsMargins(12, 12, 12, 12);

    auto* headerCard = new QFrame();
    headerCard->setObjectName("headerCard");
    auto* topBarLayout = new QHBoxLayout(headerCard);
    topBarLayout->setContentsMargins(14, 10, 14, 10);
    auto* logoLbl = new QLabel();
    QPixmap pix(":/assets/unal_logo.png");
    if (!pix.isNull()) logoLbl->setPixmap(pix.scaled(46, 46, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    auto* titleBox = new QVBoxLayout();
    auto* t1 = new QLabel("Sudoku Gröbner Solver");
    t1->setStyleSheet("font-size:18px; font-weight:800; color:#F8FAFC;");
    auto* t2 = new QLabel("Universidad Nacional de Colombia • Álgebra Computacional");
    t2->setStyleSheet("font-size:12px; font-weight:600; color:#34D399;");
    titleBox->addWidget(t1); titleBox->addWidget(t2);
    m_sizeSelector = new QComboBox();
    m_sizeSelector->addItem("9×9 (Clásico)", 9);
    m_sizeSelector->addItem("4×4 (Shidoku)", 4);
    topBarLayout->addWidget(logoLbl);
    topBarLayout->addLayout(titleBox, 1);
    topBarLayout->addWidget(m_sizeSelector);
    m_mainLayout->addWidget(headerCard);

    // Tablero inicial (9x9)
    m_board = new SudokuBoard(
        m_sudoku,
        ui->centralwidget
        );

    m_mainLayout->addWidget(m_board);

    auto* buttonLayout = new QHBoxLayout();

    m_solveButton = new QPushButton("▶ Resolver"); m_solveButton->setObjectName("primarySolveBtn");
    m_generateButton = new QPushButton("Generar");
    m_validateButton = new QPushButton("Validar");
    m_clearButton = new QPushButton("Limpiar");

    buttonLayout->addWidget(m_solveButton);
    buttonLayout->addWidget(m_generateButton);
    buttonLayout->addWidget(m_validateButton);
    buttonLayout->addWidget(m_clearButton);

    m_mainLayout->addLayout(buttonLayout);

    auto* solutionLayout = new QHBoxLayout();

    // Estado de ejecución y tiempo transcurrido
    auto* statusLayout = new QHBoxLayout();

    m_statusLabel = new QLabel("Ready");
    m_timeLabel = new QLabel("msolve time: —"); m_timeLabel->setStyleSheet("color:#34D399; font-weight:700;");

    m_statusLabel->setAlignment(Qt::AlignLeft);
    m_timeLabel->setAlignment(Qt::AlignRight);

    statusLayout->addWidget(m_statusLabel, 1);
    statusLayout->addWidget(m_timeLabel);

    m_mainLayout->addLayout(statusLayout);

    m_elapsedUpdateTimer = new QTimer(this);
    m_elapsedUpdateTimer->setInterval(100);

    connect(m_elapsedUpdateTimer, &QTimer::timeout,
            this, &MainWindow::updateElapsedTime);

    m_previousSolutionButton = new QPushButton("Anterior");
    m_nextSolutionButton = new QPushButton("Siguiente");

    m_solutionLabel = new QLabel("Sin solución calculada");
    m_solutionLabel->setAlignment(Qt::AlignCenter);

    solutionLayout->addWidget(m_previousSolutionButton);
    solutionLayout->addWidget(m_solutionLabel, 1);
    solutionLayout->addWidget(m_nextSolutionButton);

    m_mainLayout->addLayout(solutionLayout);

    m_previousSolutionButton->setEnabled(false);
    m_nextSolutionButton->setEnabled(false);

    connect(m_sizeSelector, &QComboBox::currentIndexChanged,
            this, [this](int) {
                const int newSize = m_sizeSelector->currentData().toInt();
                if (newSize != m_sudoku.size()) {
                    changeBoardSize(newSize);
                }
            });

    connect(m_generateButton, &QPushButton::clicked,
            this, &MainWindow::generateRandomPuzzle);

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

                m_statusLabel->setText("Ready");
                m_timeLabel->setText("msolve time: —");
            });

    connect(m_solveButton, &QPushButton::clicked,
            this, [this]() {

                if (m_msolveRunner->isRunning()) {
                    return;
                }

                // 1. Validar conflictos antes de preprocesar/exportar.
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

                // 2. Resaltar celdas en conflicto.
                m_board->setConflicts(conflicts);

                // 3. Detener ejecución si el tablero es inválido.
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

                setSolverUiLocked(true);

                m_solverElapsedTimer.invalidate();
                m_timeLabel->setText("msolve time: —");
                m_statusLabel->setText("Applying logical preprocessing...");

                // 4. Limpiar soluciones previas.
                m_solutions.clear();
                m_currentSolutionIndex = -1;
                updateSolutionNavigation();

                // 5. Ejecutar preprocesamiento lógico sobre una copia.
                m_preprocessResult = SudokuPreprocessor::run(m_sudoku);

                if (!m_preprocessResult.consistent) {
                    setSolverUiLocked(false);
                    m_statusLabel->setText("Finished: inconsistent board");

                    QMessageBox::information(
                        this,
                        "No solution",
                        "The board has no valid solution "
                        "(detected during logical preprocessing)."
                        );
                    return;
                }

                // 6. Capturar pistas originales antes de llenar soluciones.
                m_board->captureClues();

                // 7. Si el preprocesamiento resolvió todo el tablero, omitir msolve.
                if (m_preprocessResult.unknownCells.empty()) {
                    const int size = m_sudoku.size();
                    QVector<int> fullSolution(size * size);

                    for (int r = 0; r < size; ++r) {
                        for (int c = 0; c < size; ++c) {
                            fullSolution[r * size + c] =
                                m_preprocessResult.reducedBoard.valueAt(r, c);
                        }
                    }

                    m_solutions.push_back(fullSolution);
                    m_currentSolutionIndex = 0;

                    setSolverUiLocked(false);
                    displayCurrentSolution();

                    m_timeLabel->setText("msolve time: 0.000 s (preprocessed)");
                    m_statusLabel->setText("Solved directly by logical preprocessing");

                    QMessageBox::information(
                        this,
                        "Sudoku solved",
                        "Sudoku solved completely during logical preprocessing.\n\n"
                        "Only one solution exists (0 variables sent to msolve)."
                        );
                    return;
                }

                // 8. Exportar sistema polinomial reducido.
                const int remainingVars =
                    static_cast<int>(m_preprocessResult.unknownCells.size());

                m_statusLabel->setText(
                    QString("Generating reduced polynomial system (%1 variables)...")
                        .arg(remainingVars)
                    );

                const QString inputPath =
                    QDir::current().filePath("sudoku.ms");

                const QString outputPath =
                    QDir::current().filePath("sudoku-result.ms");

                MsolveExporter exporter(m_preprocessResult);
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

                // 9. Ejecutar msolve usando WSL con los hilos disponibles.
                const int threads = qMax(2, QThread::idealThreadCount());

                m_statusLabel->setText(
                    QString("Preparing WSL execution (%1 variables, %2 threads)...")
                        .arg(remainingVars)
                        .arg(threads)
                    );

                m_msolveRunner->solve(
                    inputPath,
                    outputPath,
                    threads
                    );
            });

    connect(m_msolveRunner,
            &MsolveRunner::finished,
            this,
            [this](bool success,
                   const QString& message,
                   const QString& outputPath) {

                m_elapsedUpdateTimer->stop();
                setSolverUiLocked(false);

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

                QVector<QVector<int>> rawSolutions;
                QString parseError;

                const int size = m_sudoku.size();
                const int expectedVariables =
                    static_cast<int>(m_preprocessResult.unknownCells.size());

                if (!MsolveParser::parseSolutions(
                        outputPath,
                        expectedVariables,
                        rawSolutions,
                        &parseError)) {

                    QMessageBox::critical(
                        this,
                        "Result parsing error",
                        parseError
                        );
                    m_statusLabel->setText("Result parsing failed");
                    return;
                }

                if (rawSolutions.isEmpty()) {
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

                // Reconstruir tableros completos (size x size) desde las soluciones reducidas.
                QVector<QVector<int>> fullSolutions;
                fullSolutions.reserve(rawSolutions.size());

                for (const QVector<int>& rawSolution : rawSolutions) {

                    if (rawSolution.size() != expectedVariables) {
                        QMessageBox::critical(
                            this,
                            "Invalid solution",
                            "The solver returned a solution with an unexpected number of variables."
                            );
                        m_statusLabel->setText("Invalid solver result");
                        return;
                    }

                    QVector<int> fullBoard(size * size);

                    for (int r = 0; r < size; ++r) {
                        for (int c = 0; c < size; ++c) {
                            fullBoard[r * size + c] =
                                m_preprocessResult.reducedBoard.valueAt(r, c);
                        }
                    }

                    for (int k = 0; k < expectedVariables; ++k) {
                        const int value = rawSolution[k];

                        if (value < 1 || value > size) {
                            QMessageBox::critical(
                                this,
                                "Invalid solution",
                                "The solver returned a value outside the Sudoku range."
                                );
                            return;
                        }

                        const auto [row, col] = m_preprocessResult.unknownCells[k];
                        fullBoard[row * size + col] = value;
                    }

                    fullSolutions.push_back(std::move(fullBoard));
                }

                m_solutions = std::move(fullSolutions);
                m_currentSolutionIndex = 0;

                displayCurrentSolution();

                m_statusLabel->setText(
                    QString("Finished: %1 solution(s) found (%2 vars in msolve)")
                        .arg(m_solutions.size())
                        .arg(expectedVariables)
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

    resize(640, 720);
}

void MainWindow::generateRandomPuzzle()
{
    if (m_msolveRunner->isRunning()) {
        return;
    }

    const int size = m_sudoku.size();
    const Sudoku generated = buildRandomSolvableSudoku(size);

    m_solutions.clear();
    m_currentSolutionIndex = -1;
    updateSolutionNavigation();

    m_board->clearClues();
    m_board->setConflicts({});

    int clueCount = 0;
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            const int val = generated.valueAt(r, c);
            m_sudoku.setValue(r, c, val);
            if (val != 0) {
                ++clueCount;
            }
        }
    }

    m_board->refresh();
    m_board->captureClues();

    const auto previewPrep = SudokuPreprocessor::run(m_sudoku);
    m_timeLabel->setText("msolve time: —");
    m_statusLabel->setText(
        QString("Generated %1×%1 puzzle (%2 clues, %3 algebraic vars)")
            .arg(size)
            .arg(clueCount)
            .arg(previewPrep.unknownCells.size())
        );
}

void MainWindow::changeBoardSize(int newSize)
{
    if (m_msolveRunner->isRunning()) {
        return;
    }

    m_sudoku = Sudoku(newSize);
    m_solutions.clear();
    m_currentSolutionIndex = -1;
    updateSolutionNavigation();

    m_statusLabel->setText("Ready");
    m_timeLabel->setText("msolve time: —");

    if (m_board != nullptr) {
        m_mainLayout->removeWidget(m_board);
        delete m_board;
        m_board = nullptr;
    }

    m_board = new SudokuBoard(m_sudoku, ui->centralwidget);
    m_mainLayout->insertWidget(1, m_board);

    if (newSize == 9) {
        resize(640, 720);
    } else {
        resize(540, 620);
    }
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
        m_solutionLabel->setText("Sin solución calculada");
        return;
    }

    m_solutionLabel->setText(
        QString("Solución %1 de %2")
            .arg(m_currentSolutionIndex + 1)
            .arg(totalSolutions)
        );
}

void MainWindow::setSolverUiLocked(bool locked)
{
    m_board->setEnabled(!locked);
    m_sizeSelector->setEnabled(!locked);

    m_solveButton->setEnabled(!locked);
    m_generateButton->setEnabled(!locked);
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
