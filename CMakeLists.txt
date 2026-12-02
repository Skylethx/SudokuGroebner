
cmake_minimum_required(VERSION 3.19)
project(SudokuGroebner LANGUAGES CXX)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets Test)

qt_standard_project_setup()

qt_add_executable(SudokuGroebner
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui

    src/core/Sudoku.cpp
    src/core/Sudoku.h
    src/core/SudokuValidator.cpp
    src/core/SudokuValidator.h
    src/core/PolynomialModel.cpp
    src/core/PolynomialModel.h
    src/core/SudokuPreprocessor.h
    src/core/SudokuPreprocessor.cpp
    src/core/MsolveExporter.cpp
    src/core/MsolveExporter.h
    src/core/MsolveRunner.cpp
    src/core/MsolveRunner.h
    src/core/MsolveParser.h
    src/core/MsolveParser.cpp

    src/ui/SudokuBoard.cpp
    src/ui/SudokuBoard.h
)

qt_add_resources(SudokuGroebner "app_resources"
    PREFIX "/"
    FILES
        assets/unal_logo.png
)

target_link_libraries(SudokuGroebner
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS SudokuGroebner
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

#qt_generate_deploy_app_script(
#    TARGET SudokuGroebner
#    OUTPUT_SCRIPT deploy_script
#    NO_UNSUPPORTED_PLATFORM_ERROR
#)
#install(SCRIPT ${deploy_script})
#
#include(CTest)
#
#if(BUILD_TESTING)
#    qt_add_executable(tst_sudoku
#        tests/tst_sudoku.cpp
#        src/core/Sudoku.cpp
#        src/core/Sudoku.h
#    )
#
#    target_link_libraries(tst_sudoku
#        PRIVATE
#            Qt6::Test
#    )
#
#    add_test(NAME SudokuTests COMMAND tst_sudoku)
#
#    qt_add_executable(tst_sudokuvalidator
#        tests/tst_sudokuvalidator.cpp
#        src/core/Sudoku.cpp
#        src/core/Sudoku.h
#        src/core/SudokuValidator.cpp
#        src/core/SudokuValidator.h
#    )
#
#    target_link_libraries(tst_sudokuvalidator
#        PRIVATE
#            Qt6::Test
#    )
#
#    add_test(NAME SudokuValidatorTests COMMAND tst_sudokuvalidator)
#endif()
