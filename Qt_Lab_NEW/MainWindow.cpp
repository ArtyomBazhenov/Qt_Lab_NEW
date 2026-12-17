#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "ShapeItem.h"
#include "TypeShapeItem.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QWidget>
#include <QDebug>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindowClass)
{
    ui->setupUi(this);
    m_shapeCounter = 0;
   // Передаём this как parent — QObject сам удалит m_db при уничтожении MainWindow.
   // Файл shapes.sqlite создастся в рабочей директории
    m_db = new DatabaseManager("shapes.sqlite", this);

    // Проверяем, что БД открылась
    if (!m_db->isConnected()) {
        qCritical() << "Failed to connect to database!";
        // Не выходим из программы, но показываем предупреждение
    }

    setWindowTitle("Rostelekom - Lab");
    resize(1000, 700);

    // Сцена = "мир" с фигурами
    scene = new QGraphicsScene(this);
    // Вид = "окно" на сцену
    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing);

    // Панель кнопок слева
    QWidget* buttonPanel = new QWidget(this);
    QVBoxLayout* btnLayout = new QVBoxLayout(buttonPanel);

    QPushButton* btnRect = new QPushButton("Rectangle", buttonPanel);
    QPushButton* btnEllipse = new QPushButton("Ellipse", buttonPanel);
    QPushButton* btnPolygon = new QPushButton("Polygon", buttonPanel);

    btnLayout->addWidget(btnRect);
    btnLayout->addWidget(btnEllipse);
    btnLayout->addWidget(btnPolygon);

    // Синтаксис connect(источник_сигнала, сигнал, получатель, слот).
// Когда пользователь кликнет на btnRect, Qt автоматически вызовет
// this->addRectangle().
    connect(btnRect, &QPushButton::clicked, this, &MainWindow::addRectangle);
    connect(btnEllipse, &QPushButton::clicked, this, &MainWindow::addEllipse);
    connect(btnPolygon, &QPushButton::clicked, this, &MainWindow::addPolygon);

    btnLayout->addStretch();

    // Собираем всё в центральный виджет
    QWidget* central = new QWidget(this);
    QHBoxLayout* mainLayout = new QHBoxLayout(central);
    mainLayout->addWidget(buttonPanel, 1);
    mainLayout->addWidget(view, 4);
    setCentralWidget(central);
    // Если в БД уже есть сохранённые фигуры (например, от предыдущего запуска),
// восстанавливаем их на сцене.
    QList<DatabaseManager::ShapeData> savedShapes = m_db->loadShapes();
    for (const auto& data : savedShapes) {
        // Конвертируем int обратно в enum ShapeType
        ShapeType type = static_cast<ShapeType>(data.type);

        // Создаём фигуру. Позицию пока ставим фиксированную (100, 100),
        // потом добавим сохранение координат в БД.
        ShapeItem* shape = new ShapeItem(type, QPointF(data.x, data.y), QSizeF(80, 60));
        shape->setShapeId(data.id);
        scene->addItem(shape);
        //ПОдключаем сигнал для загруженных фигур
        connect(shape, &ShapeItem::positionChanged, this, [this, shape](int id, qreal x, qreal y) {
            m_db->updateShapePosition(shape->shapeId(), x, y);
            });
        // Обновляем счётчик, чтобы новые фигуры не накладывались
        if (data.id >= m_shapeCounter) {
            m_shapeCounter = data.id + 1;
        }
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

// Общий метод создания фигуры. Вызывается из трёх слотов ниже.
void MainWindow::addShape(ShapeType type)
{
    // Вычисляем позицию новой фигуры так, чтобы они не накладывались.
    // Каждый новый объект сдвигается на 30px вправо и вниз от предыдущего.
    // 100 — стартовая отступ от левого-верхнего угла сцены.
    // 30 — шаг смещения. 
    qreal x = 100 + m_shapeCounter * 30;
    qreal y = 100 + m_shapeCounter * 30;

    // Стандартный размер фигуры. 
    QSizeF size(80, 60);

    // Создаём объект
    ShapeItem* shape = new ShapeItem(type, QPointF(x, y), size);

    // Кладём фигуру на сцену. С этого момента она видна и реагирует на мышь.
    scene->addItem(shape);
    //Подключаем сигнал positionChanged к слоту
    connect(shape, &ShapeItem::positionChanged, this, [this, shape](int id, qreal x, qreal y) {m_db->updateShapePosition(shape->shapeId(), x, y);});

    // Вызываем метод insertShape, который вставит запись в таблицу shapes
    // и вернёт автоматически сгенерированный ID.
    int shapeId = m_db->insertShape(type, x, y);

    // Сохраняем ID в объекте фигуры, чтобы потом можно было:
    // - удалить запись из БД при удалении фигуры со сцены
    // - обновить связи при соединении фигур
    shape->setShapeId(shapeId);

    // Увеличиваем счётчик — следующая фигура будет сдвинута ещё на 30px.
    m_shapeCounter++;

    // Отладочный вывод в консоль. Удобно, чтобы видеть, сколько фигур создали.
    qDebug() << "Added shape #" << m_shapeCounter << "type:" << static_cast<int>(type);
}

// Три тонких обёртки — каждая вызывает addShape с нужным типом.
void MainWindow::addRectangle()
{
    addShape(ShapeType::Rectangle);
}

void MainWindow::addEllipse()
{
    addShape(ShapeType::Ellipse);
}

void MainWindow::addPolygon()
{
    addShape(ShapeType::Polygon);
}