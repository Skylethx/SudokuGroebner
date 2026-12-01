#include "mainwindow.h"

#include <QApplication>

#include "src/core/Sudoku.h"

#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    Sudoku sudoku(4);

    sudoku.setValue(0, 0, 1);
    sudoku.setValue(0, 1, 2);

    qDebug() << "Tamaño:" << sudoku.size();
    qDebug() << "Primera casilla:" << sudoku.valueAt(0, 0);
    qDebug() << "Segunda casilla:" << sudoku.valueAt(0, 1);

    sudoku.clear();

    qDebug() << "Primera casilla después de limpiar:"
             << sudoku.valueAt(0, 0);

    return a.exec();
}