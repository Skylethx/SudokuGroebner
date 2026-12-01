
#include <QtTest/QtTest>

#include "../src/core/Sudoku.h"

#include <stdexcept>

class SudokuTest : public QObject
{
    Q_OBJECT

private slots:
    void createsValidBoard();
    void startsEmpty();
    void acceptsValidValues();
    void rejectsInvalidValues();
    void rejectsInvalidPositions();
    void throwsOnInvalidRead();
    void clearsBoard();
    void rejectsInvalidSizes();
};

void SudokuTest::createsValidBoard()
{
    Sudoku sudoku(4);

    QCOMPARE(sudoku.size(), 4);
}

void SudokuTest::startsEmpty()
{
    Sudoku sudoku(4);

    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            QCOMPARE(sudoku.valueAt(row, col), 0);
        }
    }
}

void SudokuTest::acceptsValidValues()
{
    Sudoku sudoku(4);

    QVERIFY(sudoku.setValue(0, 0, 1));
    QVERIFY(sudoku.setValue(1, 2, 4));
    QVERIFY(sudoku.setValue(3, 3, 0));

    QCOMPARE(sudoku.valueAt(0, 0), 1);
    QCOMPARE(sudoku.valueAt(1, 2), 4);
}

void SudokuTest::rejectsInvalidValues()
{
    Sudoku sudoku(4);

    QVERIFY(!sudoku.setValue(0, 0, -1));
    QVERIFY(!sudoku.setValue(0, 0, 5));

    QCOMPARE(sudoku.valueAt(0, 0), 0);
}

void SudokuTest::rejectsInvalidPositions()
{
    Sudoku sudoku(4);

    QVERIFY(!sudoku.setValue(-1, 0, 1));
    QVERIFY(!sudoku.setValue(0, -1, 1));
    QVERIFY(!sudoku.setValue(4, 0, 1));
    QVERIFY(!sudoku.setValue(0, 4, 1));
}

void SudokuTest::throwsOnInvalidRead()
{
    Sudoku sudoku(4);

    QVERIFY_EXCEPTION_THROWN(
        sudoku.valueAt(-1, 0),
        std::out_of_range
        );

    QVERIFY_EXCEPTION_THROWN(
        sudoku.valueAt(4, 0),
        std::out_of_range
        );
}

void SudokuTest::clearsBoard()
{
    Sudoku sudoku(4);

    sudoku.setValue(0, 0, 1);
    sudoku.setValue(1, 2, 4);

    sudoku.clear();

    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            QCOMPARE(sudoku.valueAt(row, col), 0);
        }
    }
}

QTEST_APPLESS_MAIN(SudokuTest)

#include "tst_sudoku.moc"

void SudokuTest::rejectsInvalidSizes()
{
    QVERIFY_EXCEPTION_THROWN(Sudoku(0), std::invalid_argument);
    QVERIFY_EXCEPTION_THROWN(Sudoku(-1), std::invalid_argument);
    QVERIFY_EXCEPTION_THROWN(Sudoku(3), std::invalid_argument);
    QVERIFY_EXCEPTION_THROWN(Sudoku(5), std::invalid_argument);

    Sudoku sudoku9(9);
    Sudoku sudoku16(16);

    QCOMPARE(sudoku9.size(), 9);
    QCOMPARE(sudoku16.size(), 16);
}