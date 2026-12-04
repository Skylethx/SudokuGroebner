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
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonParseError>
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

    std::vector<std::pair<int, int>> coords;
    coords.reserve(size * size);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            coords.push_back({r, c});
        }
    }
    std::shuffle(coords.begin(), coords.end(), rng);

    const int maxOpenCells = (size == 9) ? 24 : 8;
    const int minClues = (size == 9) ? 25 : 4;
    int currentClues = size * size;

    for (const auto& [r, c] : coords) {
        if (currentClues <= minClues) {
            break;
        }

        const int backup = board.valueAt(r, c);
        board.setValue(r, c, 0);

        const auto prep = SudokuPreprocessor::run(board);
        if (static_cast<int>(prep.unknownCells.size()) > maxOpenCells) {
            board.setValue(r, c, backup);
        } else {
            --currentClues;
        }
    }

    return board;
}

bool parseFlatGridFromString(const QString& text, QVector<int>& outCells, int& outSize)
{
    QString cleaned;
    cleaned.reserve(text.size());
    for (QChar ch : text) {
        if (ch.isDigit()) {
            cleaned.append(ch);
        } else if (ch == '.') {
            cleaned.append('0');
        }
    }

    if (cleaned.size() == 81) {
        outSize = 9;
    } else if (cleaned.size() == 16) {
        outSize = 4;
    } else {
        return false;
    }

    outCells.clear();
    outCells.reserve(cleaned.size());
    for (QChar ch : cleaned) {
        const int val = ch.digitValue();
        if (val < 0 || val > outSize) {
            return false;
        }
        outCells.push_back(val);
    }
    return true;
}

bool parseGridFromJsonValue(const QJsonValue& rootVal, QVector<int>& outCells, int& outSize, QString& error)
{
    if (rootVal.isString()) {
        if (parseFlatGridFromString(rootVal.toString(), outCells, outSize)) {
            return true;
        }
        error = "La cadena JSON debe tener exactamente 16 (4x4) o 81 (9x9) dígitos.";
        return false;
    }

    if (rootVal.isObject()) {
        const QJsonObject obj = rootVal.toObject();
        const QStringList candidateKeys = {"board", "grid", "puzzle", "sudoku", "cells"};
        for (const QString& key : candidateKeys) {
            if (obj.contains(key)) {
                return parseGridFromJsonValue(obj.value(key), outCells, outSize, error);
            }
        }
        error = "El objeto JSON debe incluir una clave 'board', 'grid' o 'puzzle'.";
        return false;
    }

    if (!rootVal.isArray()) {
        error = "Formato JSON no soportado. Usa una matriz 2D o un objeto con 'board'.";
        return false;
    }

    const QJsonArray arr = rootVal.toArray();
    if (arr.isEmpty()) {
        error = "El arreglo JSON está vacío.";
        return false;
    }

    // Caso A: Arreglo 2D [[...], [...], ...]
    if (arr.first().isArray()) {
        const int rows = arr.size();
        if (rows != 4 && rows != 9) {
            error = QString("Tamaño de tablero no soportado (%1x%1). Solo se admite 4x4 o 9x9.").arg(rows);
            return false;
        }

        outSize = rows;
        outCells.clear();
        outCells.reserve(rows * rows);

        for (int r = 0; r < rows; ++r) {
            if (!arr[r].isArray()) {
                error = QString("La fila %1 no es un arreglo válido.").arg(r + 1);
                return false;
            }
            const QJsonArray rowArr = arr[r].toArray();
            if (rowArr.size() != rows) {
                error = QString("La fila %1 tiene %2 columnas (se esperaban %3).")
                            .arg(r + 1)
                            .arg(rowArr.size())
                            .arg(rows);
                return false;
            }
            for (int c = 0; c < rows; ++c) {
                if (!rowArr[c].isDouble()) {
                    error = QString("Valor no numérico en fila %1, columna %2.").arg(r + 1).arg(c + 1);
                    return false;
                }
                const int val = rowArr[c].toInt(-1);
                if (val < 0 || val > rows) {
                    error = QString("Valor fuera de rango (%1) en fila %2, columna %3.")
                                .arg(val).arg(r + 1).arg(c + 1);
                    return false;
                }
                outCells.push_back(val);
            }
        }
        return true;
    }

    // Caso B: Arreglo plano 1D de 16 o 81 enteros
    if (arr.size() == 16 || arr.size() == 81) {
        outSize = (arr.size() == 81) ? 9 : 4;
        outCells.clear();
        outCells.reserve(arr.size());
        for (int i = 0; i < arr.size(); ++i) {
            if (!arr[i].isDouble()) {
                error = QString("Elemento no numérico en la posición %1.").arg(i);
                return false;
            }
            const int val = arr[i].toInt(-1);
            if (val < 0 || val > outSize) {
                error = QString("Valor fuera de rango (%1) en la posición %2.").arg(val).arg(i);
                return false;
            }
            outCells.push_back(val);
        }
        return true;
    }

    error = "El arreglo JSON debe ser de 4x4 (16 celdas) o 9x9 (81 celdas).";
    return false;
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
    if (!pix.isNull()) {
        logoLbl->setPixmap(pix.scaled(46, 46, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    auto* titleBox = new QVBoxLayout();
    auto* t1 = new QLabel("Sudoku Gröbner Solver");
    t1->setStyleSheet("font-size:18px; font-weight:800; color:#F8FAFC;");
    auto* t2 = new QLabel("Universidad Nacional de Colombia • Álgebra Computacional");
    t2->setStyleSheet("font-size:12px; font-weight:600; color:#34D399;");
    titleBox->addWidget(t1);
    titleBox->addWidget(t2);

    m_sizeSelector = new QComboBox();
    m_sizeSelector->addItem("9×9 (Clásico)", 9);
    m_sizeSelector->addItem("4×4 (Shidoku)", 4);

    topBarLayout->addWidget(logoLbl);
    topBarLayout->addLayout(titleBox, 1);
    topBarLayout->addWidget(m_sizeSelector);
    m_mainLayout->addWidget(headerCard);

    // Barra de casos de prueba predefinidos e importación JSON
    auto* dataBarLayout = new QHBoxLayout();

    m_presetSelector = new QComboBox();
    m_presetSelector->addItem("Casos de prueba (Seleccionar)...", 0);
    m_presetSelector->addItem("9×9 • AI Escargot (Arto Inkala - Difícil)", 1);
    m_presetSelector->addItem("9×9 • Clásico Estándar (30 pistas)", 2);
    m_presetSelector->addItem("9×9 • Múltiples soluciones (4 soluciones)", 3);
    m_presetSelector->addItem("4×4 • Shidoku (4 soluciones)", 4);

    m_importJsonButton = new QPushButton("Importar JSON");

    dataBarLayout->addWidget(m_presetSelector, 1);
    dataBarLayout->addWidget(m_importJsonButton);
    m_mainLayout->addLayout(dataBarLayout);

    // Tablero principal (índice 2 en m_mainLayout)
    m_board = new SudokuBoard(m_sudoku, ui->centralwidget);
    m_mainLayout->addWidget(m_board);

    auto* buttonLayout = new QHBoxLayout();

    m_solveButton = new QPushButton("▶ Resolver");
    m_solveButton->setObjectName("primarySolveBtn");
    m_generateButton = new QPushButton("Generar");
    m_validateButton = new QPushButton("Validar");
    m_clearButton = new QPushButton("Limpiar");

    buttonLayout->addWidget(m_solveButton);
    buttonLayout->addWidget(m_generateButton);
    buttonLayout->addWidget(m_validateButton);
    buttonLayout->addWidget(m_clearButton);

    m_mainLayout->addLayout(buttonLayout);

    auto* statusLayout = new QHBoxLayout();

    m_statusLabel = new QLabel("Ready");
    m_timeLabel = new QLabel("msolve time: —");
    m_timeLabel->setStyleSheet("color:#34D399; font-weight:700;");

    m_statusLabel->setAlignment(Qt::AlignLeft);
    m_timeLabel->setAlignment(Qt::AlignRight);

    statusLayout->addWidget(m_statusLabel, 1);
    statusLayout->addWidget(m_timeLabel);

    m_mainLayout->addLayout(statusLayout);

    m_elapsedUpdateTimer = new QTimer(this);
    m_elapsedUpdateTimer->setInterval(100);

    connect(m_elapsedUpdateTimer, &QTimer::timeout,
            this, &MainWindow::updateElapsedTime);

    auto* solutionLayout = new QHBoxLayout();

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

    connect(m_presetSelector, &QComboBox::currentIndexChanged,
            this, [this](int idx) {
                const int presetId = m_presetSelector->itemData(idx).toInt();
                if (presetId > 0) {
                    loadPresetPuzzle(presetId);
                }
            });

    connect(m_importJsonButton, &QPushButton::clicked,
            this, &MainWindow::importJsonPuzzle);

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
                    if (hasConflicts) break;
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

                m_presetSelector->blockSignals(true);
                m_presetSelector->setCurrentIndex(0);
                m_presetSelector->blockSignals(false);

                m_statusLabel->setText("Ready");
                m_timeLabel->setText("msolve time: —");
            });

    connect(m_solveButton, &QPushButton::clicked,
            this, [this]() {
                if (m_msolveRunner->isRunning()) {
                    return;
                }

                auto conflicts = SudokuValidator::getConflicts(m_sudoku);

                bool hasConflicts = false;
                for (const auto& row : conflicts) {
                    for (bool conflict : row) {
                        if (conflict) {
                            hasConflicts = true;
                            break;
                        }
                    }
                    if (hasConflicts) break;
                }

                m_board->setConflicts(conflicts);

                if (hasConflicts) {
                    m_solutions.clear();
                    m_currentSolutionIndex = -1;
                    updateSolutionNavigation();

                    QMessageBox::warning(
                        this,
                        "Invalid Sudoku",
                        "The board contains conflicts.\n\n"
                        "Please correct the highlighted cells before solving."
                    );
                    return;
                }

                setSolverUiLocked(true);

                m_solverElapsedTimer.invalidate();
                m_timeLabel->setText("msolve time: —");
                m_statusLabel->setText("Applying logical preprocessing...");

                m_solutions.clear();
                m_currentSolutionIndex = -1;
                updateSolutionNavigation();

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

                m_board->captureClues();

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

                m_polynomialModel = PolynomialModel(m_preprocessResult);

                const int openCells =
                    static_cast<int>(m_preprocessResult.unknownCells.size());
                const int binaryVars = m_polynomialModel.variableCount();

                m_statusLabel->setText(
                    QString("Generating quadratic 0-1 polynomial system (%1 cells, %2 binary vars)...")
                        .arg(openCells)
                        .arg(binaryVars)
                );

                const QString inputPath = QDir::current().filePath("sudoku.ms");
                const QString outputPath = QDir::current().filePath("sudoku-result.ms");

                MsolveExporter exporter(m_preprocessResult);
                std::string error;

                if (!exporter.writeInputFile(inputPath.toStdString(), &error)) {
                    QMessageBox::critical(
                        this,
                        "Export error",
                        QString::fromStdString(error)
                    );

                    setSolverUiLocked(false);
                    m_statusLabel->setText("Export failed");
                    return;
                }

                const int threads = qMax(2, QThread::idealThreadCount());

                m_statusLabel->setText(
                    QString("Solving in msolve (%1 binary vars, %2 threads)...")
                        .arg(binaryVars)
                        .arg(threads)
                );

                m_msolveRunner->solve(inputPath, outputPath, threads);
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

                const int expectedVariables = m_polynomialModel.variableCount();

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

                QVector<QVector<int>> fullSolutions;
                fullSolutions.reserve(rawSolutions.size());

                for (const QVector<int>& rawSolution : rawSolutions) {
                    QVector<int> fullBoard;
                    QString decodeError;

                    if (!m_polynomialModel.decodeSolution(rawSolution, fullBoard, &decodeError)) {
                        QMessageBox::critical(
                            this,
                            "Invalid solution",
                            decodeError
                        );
                        m_statusLabel->setText("Invalid solver result");
                        return;
                    }

                    fullSolutions.push_back(std::move(fullBoard));
                }

                m_solutions = std::move(fullSolutions);
                m_currentSolutionIndex = 0;

                displayCurrentSolution();

                m_statusLabel->setText(
                    QString("Finished: %1 solution(s) found (%2 binary vars in msolve)")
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

    resize(640, 760);
}

void MainWindow::loadBoardData(const QVector<int>& flatCells, int boardSize, const QString& sourceLabel)
{
    if (m_msolveRunner->isRunning() || flatCells.size() != boardSize * boardSize) {
        return;
    }

    if (m_sudoku.size() != boardSize) {
        m_sizeSelector->blockSignals(true);
        const int sizeIdx = m_sizeSelector->findData(boardSize);
        if (sizeIdx >= 0) {
            m_sizeSelector->setCurrentIndex(sizeIdx);
        }
        m_sizeSelector->blockSignals(false);
        changeBoardSize(boardSize);
    }

    m_solutions.clear();
    m_currentSolutionIndex = -1;
    updateSolutionNavigation();

    m_board->clearClues();
    m_board->setConflicts({});

    int clueCount = 0;
    for (int r = 0; r < boardSize; ++r) {
        for (int c = 0; c < boardSize; ++c) {
            const int val = flatCells[r * boardSize + c];
            m_sudoku.setValue(r, c, val);
            if (val != 0) {
                ++clueCount;
            }
        }
    }

    m_board->refresh();
    m_board->captureClues();

    const auto conflicts = SudokuValidator::getConflicts(m_sudoku);
    m_board->setConflicts(conflicts);

    const auto previewPrep = SudokuPreprocessor::run(m_sudoku);
    const PolynomialModel previewModel(previewPrep);

    m_timeLabel->setText("msolve time: —");
    m_statusLabel->setText(
        QString("%1 (%2 clues, %3 open cells, %4 binary vars)")
            .arg(sourceLabel)
            .arg(clueCount)
            .arg(previewPrep.unknownCells.size())
            .arg(previewModel.variableCount())
    );
}

void MainWindow::loadPresetPuzzle(int presetIndex)
{
    if (m_msolveRunner->isRunning()) {
        return;
    }

    if (presetIndex == 1) {
        // AI Escargot (Arto Inkala, 2006) — 23 pistas, solución única
        const QVector<int> aiEscargot = {
            1, 0, 0,  0, 0, 7,  0, 9, 0,
            0, 3, 0,  0, 2, 0,  0, 0, 8,
            0, 0, 9,  6, 0, 0,  5, 0, 0,
            0, 0, 5,  3, 0, 0,  9, 0, 0,
            0, 1, 0,  0, 8, 0,  0, 0, 2,
            6, 0, 0,  0, 0, 4,  0, 0, 0,
            3, 0, 0,  0, 0, 0,  0, 1, 0,
            0, 4, 0,  0, 0, 0,  0, 0, 7,
            0, 0, 7,  0, 0, 0,  3, 0, 0
        };
        loadBoardData(aiEscargot, 9, "Loaded AI Escargot");
    } else if (presetIndex == 2) {
        // Clásico estándar (30 pistas, solución única)
        const QVector<int> classic = {
            5, 3, 0,  0, 7, 0,  0, 0, 0,
            6, 0, 0,  1, 9, 5,  0, 0, 0,
            0, 9, 8,  0, 0, 0,  0, 6, 0,
            8, 0, 0,  0, 6, 0,  0, 0, 3,
            4, 0, 0,  8, 0, 3,  0, 0, 1,
            7, 0, 0,  0, 2, 0,  0, 0, 6,
            0, 6, 0,  0, 0, 0,  2, 8, 0,
            0, 0, 0,  4, 1, 9,  0, 0, 5,
            0, 0, 0,  0, 8, 0,  0, 7, 9
        };
        loadBoardData(classic, 9, "Loaded Classic 9×9");
    } else if (presetIndex == 3) {
        // 9x9 con exactamente 4 soluciones algebraicas (ideal para navegación)
        const QVector<int> multi9x9 = {
            5, 3, 0,  6, 7, 8,  9, 0, 2,
            6, 7, 2,  1, 9, 5,  3, 4, 8,
            1, 0, 8,  3, 4, 2,  5, 6, 0,
            8, 5, 9,  0, 6, 1,  4, 2, 3,
            4, 2, 6,  8, 0, 3,  7, 9, 1,
            7, 1, 3,  9, 2, 0,  8, 5, 6,
            9, 6, 0,  5, 3, 7,  2, 0, 4,
            2, 0, 7,  4, 1, 9,  6, 3, 0,
            3, 4, 5,  2, 8, 6,  1, 7, 9
        };
        loadBoardData(multi9x9, 9, "Loaded Multi-Solution 9×9");
    } else if (presetIndex == 4) {
        // Shidoku 4x4 con 4 soluciones
        const QVector<int> shidoku = {
            1, 2, 0, 0,
            3, 4, 0, 0,
            0, 0, 1, 2,
            0, 0, 3, 4
        };
        loadBoardData(shidoku, 4, "Loaded Shidoku 4×4");
    }
}

void MainWindow::importJsonPuzzle()
{
    if (m_msolveRunner->isRunning()) {
        return;
    }

    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Importar Sudoku desde JSON",
        QDir::currentPath(),
        "Archivos JSON (*.json);;Todos los archivos (*.*)"
    );

    if (filePath.isEmpty()) {
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Error al abrir archivo", "No se pudo abrir el archivo JSON seleccionado.");
        return;
    }

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &jsonError);
    if (jsonError.error != QJsonParseError::NoError || doc.isNull()) {
        QMessageBox::critical(
            this,
            "JSON inválido",
            QString("Error de sintaxis en el JSON: %1").arg(jsonError.errorString())
        );
        return;
    }

    QJsonValue rootValue;
    if (doc.isObject()) {
        rootValue = doc.object();
    } else if (doc.isArray()) {
        rootValue = doc.array();
    } else {
        QMessageBox::critical(this, "JSON inválido", "El archivo JSON no contiene un objeto ni un arreglo válido.");
        return;
    }

    QVector<int> cells;
    int boardSize = 0;
    QString parseError;

    if (!parseGridFromJsonValue(rootValue, cells, boardSize, parseError)) {
        QMessageBox::critical(this, "Formato JSON no válido", parseError);
        return;
    }

    m_presetSelector->blockSignals(true);
    m_presetSelector->setCurrentIndex(0);
    m_presetSelector->blockSignals(false);

    const QString fileName = QFileInfo(filePath).fileName();
    loadBoardData(cells, boardSize, QString("Imported %1").arg(fileName));
}

void MainWindow::generateRandomPuzzle()
{
    if (m_msolveRunner->isRunning()) {
        return;
    }

    const int size = m_sudoku.size();
    const Sudoku generated = buildRandomSolvableSudoku(size);

    QVector<int> flat(size * size);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            flat[r * size + c] = generated.valueAt(r, c);
        }
    }

    m_presetSelector->blockSignals(true);
    m_presetSelector->setCurrentIndex(0);
    m_presetSelector->blockSignals(false);

    loadBoardData(flat, size, QString("Generated %1×%1 puzzle").arg(size));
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
    m_mainLayout->insertWidget(2, m_board);

    if (newSize == 9) {
        resize(640, 760);
    } else {
        resize(540, 660);
    }
}

void MainWindow::displayCurrentSolution()
{
    if (m_currentSolutionIndex < 0 ||
        m_currentSolutionIndex >= m_solutions.size()) {
        return;
    }

    const QVector<int>& solution = m_solutions[m_currentSolutionIndex];
    const int size = m_sudoku.size();

    if (solution.size() != size * size) {
        return;
    }

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            m_sudoku.setValue(row, col, solution[row * size + col]);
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
        hasMultipleSolutions && m_currentSolutionIndex > 0
    );

    m_nextSolutionButton->setEnabled(
        hasMultipleSolutions && m_currentSolutionIndex < totalSolutions - 1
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
    m_presetSelector->setEnabled(!locked);
    m_importJsonButton->setEnabled(!locked);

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

    const qint64 elapsedMilliseconds = m_solverElapsedTimer.elapsed();
    const double elapsedSeconds = elapsedMilliseconds / 1000.0;

    m_timeLabel->setText(
        QString("msolve time: %1 s").arg(elapsedSeconds, 0, 'f', 3)
    );
}

MainWindow::~MainWindow()
{
    delete m_board;
    delete ui;
}
