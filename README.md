# SudokuGroebner

A Sudoku solver based on **Gröbner bases** and the [msolve](https://msolve.lip6.fr/) computer algebra system.

SudokuGroebner is an academic C++ project (Computational Algebra — Universidad Nacional de Colombia) that models 4×4 (Shidoku) and 9×9 (Standard Sudoku) puzzles as multivariate polynomial systems over $\mathbb{Q}$ and computes their affine variety using Gröbner bases.

The application provides a graphical interface built with Qt Widgets and invokes `msolve` asynchronously through Windows Subsystem for Linux (WSL 2).

## Current status

The solver pipeline is fully functional for both **Shidoku (4×4)** and **Standard Sudoku (9×9)** boards.

### Implemented features

- **Board & Validation:** Interactive 4×4 and 9×9 board representation with real-time conflict highlighting (`Sudoku`, `SudokuValidator`, `SudokuBoard`).
- **Exact Logical Preprocessing:** Deterministic constraint propagation (*Naked Singles*, *Hidden Singles*, and *Locked Candidates*) prior to algebraic modeling (`SudokuPreprocessor`). Trivial puzzles are resolved in `0.000 s` without invoking `msolve`, and inconsistent boards are detected immediately.
- **Optimized Binary 0–1 Polynomial Model:** Sparse quadratic formulation over $\mathbb{Q}$ using binary indicator variables $x_{r,c,v} \in \{0,1\}$ (`PolynomialModel`), resolving hard 9×9 boards in ~1.5–3.5 seconds.
- **Multi-threaded WSL Integration:** Exports polynomial systems to `.ms` format (`MsolveExporter`), runs `msolve` asynchronously via `QProcess` across available CPU threads (`MsolveRunner`), and parses all real solutions (`MsolveParser`).
- **Multiple Solution Navigation:** Detects unique, multiple, or nonexistent solutions and allows stepping through every valid board in the solution set.
- **Puzzle Generator:** Generates valid, solvable 4×4 and 9×9 puzzles on demand using `std::mt19937` (`<random>`) by applying Sudoku-preserving algebraic symmetries (symbol, band, row, and column permutations, plus transposition) with preprocessor-bounded difficulty.
- **Test Presets & JSON Import:** Built-in benchmark cases (26-clue hard 9×9, classic 9×9, multi-solution 9×9, and 4×4 Shidoku) alongside a flexible JSON importer (`ejemplo_sudoku.json`).
- **Unit Tests:** Automated test suite using Qt Test (`tst_sudoku`, `tst_sudokuvalidator`).

## Mathematical model

Rather than encoding cell values $x_{r,c} \in \{1,\dots,N\}$ with high-degree polynomials ($\prod_{k=1}^N (x_{r,c} - k) = 0$ of degree $N$ and difference quotients of degree $N-1$), SudokuGroebner formulates a sparse binary system over $\mathbb{Q}[x_1, \dots, x_m]$ using only the active candidates surviving preprocessing:

1. **Boolean domain constraints (degree 2):**
   $$x_{r,c,v}^2 - x_{r,c,v} = 0 \implies x_{r,c,v} \in \{0, 1\}$$
2. **Cell uniqueness constraints (degree 1):** Each open cell $(r,c)$ with candidate set $D_{r,c}$ takes exactly one value:
   $$\sum_{v \in D_{r,c}} x_{r,c,v} - 1 = 0$$
3. **Unit uniqueness constraints (degree 1):** For every row, column, and $\sqrt{N}\times\sqrt{N}$ subgrid $U$, each unplaced digit $v$ appears once:
   $$\sum_{(r,c) \in U} x_{r,c,v} - 1 = 0$$

Because computations are performed in characteristic $0$ ($\mathbb{Q}$), the idempotency equations $x_i^2 - x_i = 0$ together with the linear sum equations $\sum x_i - 1 = 0$ already enforce mutual exclusion ($1 + 1 = 2 \neq 1$), eliminating redundant cross-product polynomials ($x_a x_b = 0$) and accelerating `msolve`'s F4 reduction.

## Technologies

- **Language & UI:** C++17, Qt 6 (Qt Core, Qt Widgets, Qt Test)
- **Build System:** CMake 3.19+, Microsoft Visual Studio 2022 / MSVC
- **Computer Algebra Engine:** `msolve` running on Ubuntu via WSL 2

## Architecture

The application is divided into two main layers:

- **Windows Application (C++ / Qt 6):** Handles board interaction, logical preprocessing, sparse polynomial generation, JSON parsing, random puzzle generation, and solution visualization.
- **Symbolic Engine (WSL 2 / Ubuntu):** Runs `msolve` using `degrevlex` Gröbner basis computation (F4 algorithm) and Rational Univariate Representation (RUR) to isolate all exact solutions in $\mathbb{Q}$.

## Requirements

1. Windows 10 or Windows 11.
2. Visual Studio 2022 with the MSVC C++ build tools.
3. CMake 3.19 or newer.
4. Qt 6.5 or newer (`Qt Core`, `Qt Widgets`, `Qt Test`, MSVC 2022 64-bit kit).
5. WSL 2 with an Ubuntu distribution.
6. `msolve` installed and available on `PATH` inside Ubuntu (`which msolve`).

## Building

Clone the repository:

```bash
git clone [https://github.com/Skylethx/SudokuGroebner.git](https://github.com/Skylethx/SudokuGroebner.git)
cd SudokuGroebner
```

Configure the project using CMake (adjust `CMAKE_PREFIX_PATH` to your local Qt MSVC installation):

```powershell
cmake -S . -B build `
  -DCMAKE_PREFIX_PATH="D:/Qt/6.12.0/msvc2022_64" `
  -DCMAKE_BUILD_TYPE=Debug
```

Build:

```powershell
cmake --build build --config Debug
```

Alternatively, open the project directory in Qt Creator, select an MSVC 2022 64-bit kit, and build the `SudokuGroebner` target.

## Running tests

Run the unit test suite with CTest:

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

## Running the application

Launch the generated executable from the project root:

```powershell
.\build\Debug\SudokuGroebner.exe
```

Ensure WSL 2 is enabled and `msolve` is installed in Ubuntu before solving a puzzle.

### Importing puzzles via JSON

Click **Importar JSON** in the toolbar to load external 4×4 or 9×9 puzzles (see `ejemplo_sudoku.json`). Supported JSON structures include:

- A 2D array (`9×9` or `4×4` integers, using `0` for empty cells).
- A flat array of `81` or `16` integers.
- An object containing a `"board"`, `"grid"`, or `"puzzle"` key with any of the formats above or an 81/16-character digit string.

## Project structure

```text
SudokuGroebner/
├── CMakeLists.txt
├── README.md
├── ejemplo_sudoku.json
├── main.cpp
├── mainwindow.cpp
├── mainwindow.h
├── mainwindow.ui
├── src/
│   ├── core/
│   │   ├── Sudoku.*
│   │   ├── SudokuValidator.*
│   │   ├── SudokuPreprocessor.*
│   │   ├── PolynomialModel.*
│   │   ├── MsolveExporter.*
│   │   ├── MsolveRunner.*
│   │   └── MsolveParser.*
│   └── ui/
│       └── SudokuBoard.*
└── tests/
    ├── tst_sudoku.cpp
    └── tst_sudokuvalidator.cpp
```

## Roadmap

- Extend board support to 16×16 (Hexadoku) grids.
- Add an in-app benchmark view comparing preprocessing vs. F4 solving metrics across puzzle difficulties.
- Package a standalone Windows release build with bundled Qt runtime DLLs.
- Compare Gröbner basis solving times against SAT and Dancing Links (DLX) implementations.

## License

No license has been selected for this project yet. All rights are reserved by default. Please contact the project owners before reusing or redistributing the code.