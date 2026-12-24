#pragma once
#include "ui_MainWindow.h"
#include "TypeShapeItem.h"
#include "DatabaseManager.h"
#include "ShapeItem.h"

#include <QtWidgets/QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsLineItem>
#include <QMap>
#include <QVector>
#include <QTimer>
#include <QTabWidget>
#include <QTableView>
#include <QSqlTableModel>
#include <QPushButton>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindowClass; };
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();
    bool m_connectMode;          // true = сейчас соединяем фигуры
    int m_firstSelectedId;       // id первой выбранной фигуры (-1 = ещё не выбрана)

    // Карта "id фигуры -> объект" 
    // Нужна, чтобы по id из сигнала clicked() найти фигуру и взять её центр.
    QMap<int, ShapeItem*> m_shapes;

    //Список всех связей с линиями 
    // Одна запись = одна линия между двумя фигурами.
    struct Connection {
        int from;                    // id первой фигуры
        int to;                      // id второй фигуры
        QGraphicsLineItem* line;     // указатель на линию на сцене
    };
    QVector<Connection> m_connections;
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
    // Логика соединения 
    void toggleConnectMode();          // включение/выключение режима
    void onShapeClicked(int id);       // слот: клик по фигуре
    void onShapeRightClicked(int id);
    void deleteShapeWithConnections(int id);
    void connectShapes(int id1, int id2);  // создать связь id1-id2
    bool connectionExists(int id1, int id2); // проверка дубликата
    void updateConnectionLines();      // пересчёт координат всех линий
    void restoreConnections();         // восстановить линии из БД при старте

    // Общий метод для создания фигуры любого типа.
    // Вызывается из трёх слотов выше, чтобы не дублировать код.
    // Принимает тип (enum ShapeType)
    void addShape(ShapeType type);

    QTabWidget* tabWidget;           // Переключатель между графом и таблицей
    QTableView* tableView;           // Сама таблица
    QSqlTableModel* tableModel;      // Модель данных из БД
    QPushButton* btnRefreshTable;    // Кнопка обновления таблицы
    QPushButton* btnFilterAll;       // Фильтр: показать все
    QPushButton* btnFilterRect;      // Фильтр: только прямоугольники
    QPushButton* btnFilterEllipse;   // Фильтр: только эллипсы
    QPushButton* btnFilterPolygon;   // Фильтр: только многоугольники

    void setupTableView();           // Метод настройки таблицы
    void onTableDoubleClicked(const QModelIndex& index);  // Двойной клик по строке
    void applyFilter(int type);      // Применить фильтр по типу фигуры

};