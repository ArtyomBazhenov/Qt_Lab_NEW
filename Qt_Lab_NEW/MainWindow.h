#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_MainWindow.h"
#include "TypeShapeItem.h"
#include "DatabaseManager.h"
#include "ShapeItem.h"

#include <QGraphicsScene>
#include <QGraphicsView>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindowClass; };
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindowClass* ui;
    QGraphicsScene* scene;
    QGraphicsView* view;

    // Счётчик добавленных фигур. Нужен, чтобы новые фигуры
    // не накладывались друг на друга в одну точку (0,0).
    // Каждый раз при добавлении увеличиваем и смещаем позицию.
    int m_shapeCounter;
    // Указатель на менеджер базы данных.
    // Создаётся в конструкторе, удаляется автоматически (parent = this).
    DatabaseManager* m_db;
    // Три слота — по одному на каждую кнопку.
    // "Слот" в Qt — это обычный метод, который вызывается
    // автоматически, когда связанный с ним сигнал срабатывает.
    // Сигнал clicked() у QPushButton шлётся сам при клике мышкой.
    void addRectangle();
    void addEllipse();
    void addPolygon();

    // Общий метод для создания фигуры любого типа.
    // Вызывается из трёх слотов выше, чтобы не дублировать код.
    // Принимает тип (enum ShapeType)
    void addShape(ShapeType type);
};