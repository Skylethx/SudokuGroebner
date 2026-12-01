# SudokuGroebner

A Sudoku solver based on **Gröbner bases** and the [msolve](https://msolve.lip6.fr/) computer algebra system.

SudokuGroebner is an academic C++ project that models Sudoku puzzles as polynomial systems and uses Gröbner basis computations to find their solutions.

The application provides a graphical interface built with Qt Widgets and runs msolve through Windows Subsystem for Linux (WSL).

## Current status

The project is under active development.

Implemented features:

- Sudoku board representation and validation.
- Polynomial system generation for Sudoku constraints.
- Domain equations and clue equations.
- Export of polynomial systems to msolve input files.
- Integration with msolve through WSL using QProcess.
- Asynchronous solver execution.
- Parsing of msolve results.
- Detection of unique, multiple, and nonexistent solutions.
- Navigation between multiple solutions.
- Basic unit tests for Sudoku and SudokuValidator.

Currently, the main tested configuration is **Shidoku (4×4)**. Generalization to standard Sudoku (9×9), performance benchmarking, and parallelism optimization are planned.

## Technologies

- C++
- Qt 6 (Qt Widgets and Qt Test)
- CMake
- Microsoft Visual Studio 2022 / MSVC
- Windows Subsystem for Linux 2 (WSL 2)
- Ubuntu
- msolve

## Architecture

The application is divided into two main parts:

- **Windows application:** Qt-based graphical interface and C++ application logic.
- **Algebra engine:** msolve running inside Ubuntu through WSL.

The application exports the polynomial system to a file, invokes msolve through WSL, and reads the resulting solutions.

## Requirements

To build and run the project, you need:

1. Windows 10 or Windows 11.
2. Visual Studio 2022 with the MSVC C++ build tools.
3. CMake 3.19 or newer.
4. Qt 6.5 or newer, including:
   - Qt Core
   - Qt Widgets
   - Qt Test
   - An MSVC 2022 64-bit kit.
5. WSL 2 with an Ubuntu distribution.
6. msolve installed and accessible from the Ubuntu terminal.

The project currently assumes that `wsl.exe` is accessible from Windows and that msolve can be invoked inside WSL.

## Building

Clone the repository:

```bash
git clone https://github.com/Skylethx/SudokuGroebner.git
cd SudokuGroebner
```

Configure the project using CMake. Replace the Qt path with the location of your Qt MSVC installation:

```powershell
cmake -S . -B build `
  -DCMAKE_PREFIX_PATH="D:/Qt/6.12.0/msvc2022_64" `
  -DCMAKE_BUILD_TYPE=Debug
```

Build:

```powershell
cmake --build build --config Debug
```

Alternatively, open the project directory in Qt Creator, configure an MSVC 2022 64-bit kit, and build the `SudokuGroebner` target.

## Running tests

Run the test suite with CTest:

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

## Running the application

Launch the generated `SudokuGroebner.exe` from the build directory.

Make sure WSL 2 is installed, Ubuntu is configured, and msolve is available inside the WSL environment before attempting to solve a puzzle.

## Project structure

```text
SudokuGroebner/
├── CMakeLists.txt
├── main.cpp
├── mainwindow.cpp
├── mainwindow.h
├── mainwindow.ui
├── src/
│   ├── core/
│   │   ├── Sudoku.*
│   │   ├── SudokuValidator.*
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

- Complete the Gröbner basis-based solver.
- Generalize the polynomial model to standard 9×9 Sudoku and larger supported sizes.
- Benchmark solver execution times.
- Investigate msolve parallelism and optimize performance.
- Prepare a distributable Windows version.

Alternative solving strategies, such as SAT, Dancing Links, and backtracking, may be explored in future development stages.

## License

No license has been selected for this project yet. All rights are reserved by default. Please contact the project owner before reusing or redistributing the code.