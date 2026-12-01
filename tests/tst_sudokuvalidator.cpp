
#include <QtTest/QtTest>

#include "../src/core/Sudoku.h"
#include "../src/core/SudokuValidator.h"

class SudokuValidatorTest : public QObject
{
    Q_OBJECT

private slots:
    void acceptsValidPartialBoard();
    void rejectsDuplicateInRow();
    void rejectsDuplicateInColumn();
    void rejectsDuplicateInBlock();
    void rejectsInvalidRow();
    void rejectsInvalidColumn();
    void rejectsInvalidBlock();
    void acceptsValidNineByNineBoard();
};

void SudokuValidatorTest::acceptsValidPartialBoard()
{
    Sudoku sudoku(4);

    sudoku.setValue(0, 0, 1);
    sudoku.setValue(0, 1, 2);
    sudoku.setValue(1, 2, 3);

    QVERIFY(SudokuValidator::isValid(sudoku));
}

void SudokuValidatorTest::rejectsDuplicateInRow()
{
    Sudoku sudoku(4);

    sudoku.setValue(0, 0, 1);
    sudoku.setValue(0, 2, 1);

    QVERIFY(!SudokuValidator::isValidRow(sudoku, 0));
    QVERIFY(!SudokuValidator::isValid(sudoku));
}

void SudokuValidatorTest::rejectsDuplicateInColumn()
{
    Sudoku sudoku(4);

    sudoku.setValue(0, 1, 2);
    sudoku.setValue(2, 1, 2);

    QVERIFY(!SudokuValidator::isValidColumn(sudoku, 1));
    QVERIFY(!SudokuValidator::isValid(sudoku));
}

void SudokuValidatorTest::rejectsDuplicateInBlock()
{
    Sudoku sudoku(4);

    sudoku.setValue(0, 0, 3);
    sudoku.setValue(1, 1, 3);

    QVERIFY(!SudokuValidator::isValidBlock(sudoku, 0, 0));
    QVERIFY(!SudokuValidator::isValid(sudoku));
}

void SudokuValidatorTest::rejectsInvalidRow()
{
    Sudoku sudoku(4);

    QVERIFY(!SudokuValidator::isValidRow(sudoku, -1));
    QVERIFY(!SudokuValidator::isValidRow(sudoku, 4));
}

void SudokuValidatorTest::rejectsInvalidColumn()
{
    Sudoku sudoku(4);

    QVERIFY(!SudokuValidator::isValidColumn(sudoku, -1));
    QVERIFY(!SudokuValidator::isValidColumn(sudoku, 4));
}

void SudokuValidatorTest::rejectsInvalidBlock()
{
    Sudoku sudoku(4);

    QVERIFY(!SudokuValidator::isValidBlock(sudoku, -1, 0));
    QVERIFY(!SudokuValidator::isValidBlock(sudoku, 0, 2));
}

void SudokuValidatorTest::acceptsValidNineByNineBoard()
{
    Sudoku sudoku(9);

    sudoku.setValue(0, 0, 1);
    sudoku.setValue(0, 1, 2);
    sudoku.setValue(1, 3, 4);
    sudoku.setValue(3, 3, 5);

    QVERIFY(SudokuValidator::isValid(sudoku));
}

QTEST_APPLESS_MAIN(SudokuValidatorTest)

#include "tst_sudokuvalidator.moc"
