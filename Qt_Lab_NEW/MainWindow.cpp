#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "ShapeItem.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindowClass)
{
    ui->setupUi(this);
    setWindowTitle("Rostelekom - Lab (Qt + SQLite)");
    resize(1000, 700);

    // —цена = "мир" с фигурами
    scene = new QGraphicsScene(this);
    // ¬ид = "окно" на сцену
    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing);

    // ѕанель кнопок слева
    QWidget* buttonPanel = new QWidget(this);
    QVBoxLayout* btnLayout = new QVBoxLayout(buttonPanel);

    QPushButton* btnRect = new QPushButton("Rectangle", buttonPanel);
    QPushButton* btnEllipse = new QPushButton("Ellipse", buttonPanel);
    QPushButton* btnPolygon = new QPushButton("Polygon", buttonPanel);

    btnLayout->addWidget(btnRect);
    btnLayout->addWidget(btnEllipse);
    btnLayout->addWidget(btnPolygon);
    btnLayout->addStretch();

    // —обираем всЄ в центральный виджет
    QWidget* central = new QWidget(this);
    QHBoxLayout* mainLayout = new QHBoxLayout(central);
    mainLayout->addWidget(buttonPanel, 1);
    mainLayout->addWidget(view, 4);
    setCentralWidget(central);
    //Test
    ShapeItem* testRect = new ShapeItem(ShapeType::Rectangle, QPointF(100, 100), QSizeF(80, 60));
    scene->addItem(testRect);
}

MainWindow::~MainWindow()
{
    delete ui;
}