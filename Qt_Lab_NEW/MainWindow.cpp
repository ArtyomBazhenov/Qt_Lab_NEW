#pragma execution_character_set("utf-8")
#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "ShapeItem.h"
#include "TypeShapeItem.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QWidget>
#include <QDebug>
#include <QMenu>
#include <QAction>
#include <QCursor>
#include <QTabWidget>
#include <QTableView>
#include <QSqlTableModel>
#include <QHeaderView>
#include <QMessageBox>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindowClass)
{
    ui->setupUi(this);
    m_shapeCounter = 0;

    m_connectMode = false;
    m_firstSelectedId = -1;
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
    QPushButton* btnConnect = new QPushButton("Соединить", buttonPanel);
    btnConnect->setCheckable(true);

    btnLayout->addWidget(btnRect);
    btnLayout->addWidget(btnEllipse);
    btnLayout->addWidget(btnPolygon);
    btnLayout->addWidget(btnConnect);
    // Синтаксис connect(источник_сигнала, сигнал, получатель, слот).
// Когда пользователь кликнет на btnRect, Qt автоматически вызовет
// this->addRectangle().
    connect(btnRect, &QPushButton::clicked, this, &MainWindow::addRectangle);
    connect(btnEllipse, &QPushButton::clicked, this, &MainWindow::addEllipse);
    connect(btnPolygon, &QPushButton::clicked, this, &MainWindow::addPolygon);
    connect(btnConnect, &QPushButton::toggled, this, &MainWindow::toggleConnectMode);

    btnLayout->addStretch();

    // Используем QTabWidget вместо простого layout
    // Первая вкладка — графическая сцена (то, что уже есть)
    // Вторая вкладка — таблица с данными из БД

    QWidget* graphTab = new QWidget(this);
    QHBoxLayout* graphLayout = new QHBoxLayout(graphTab);
    graphLayout->addWidget(buttonPanel, 1);
    graphLayout->addWidget(view, 4);

    // Создаём QTabWidget
    tabWidget = new QTabWidget(this);
    tabWidget->addTab(graphTab, "Граф");

    // Вторая вкладка — таблица
    QWidget* tableTab = new QWidget(this);
    QVBoxLayout* tableLayout = new QVBoxLayout(tableTab);

    // Кнопки фильтрации
    QWidget* filterPanel = new QWidget(tableTab);
    QHBoxLayout* filterLayout = new QHBoxLayout(filterPanel);

    btnRefreshTable = new QPushButton("Обновить", filterPanel);
    btnFilterAll = new QPushButton("Все", filterPanel);
    btnFilterRect = new QPushButton("Прямоугольники", filterPanel);
    btnFilterEllipse = new QPushButton("Эллипсы", filterPanel);
    btnFilterPolygon = new QPushButton("Многоугольники", filterPanel);

    filterLayout->addWidget(btnRefreshTable);
    filterLayout->addWidget(btnFilterAll);
    filterLayout->addWidget(btnFilterRect);
    filterLayout->addWidget(btnFilterEllipse);
    filterLayout->addWidget(btnFilterPolygon);
    filterLayout->addStretch();

    // Сама таблица
    tableView = new QTableView(tableTab);
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setAlternatingRowColors(true);
    tableView->setSortingEnabled(true);

    tableLayout->addWidget(filterPanel);
    tableLayout->addWidget(tableView);

    tabWidget->addTab(tableTab, "Таблица");

    setCentralWidget(tabWidget);

    // Настраиваем таблицу
    setupTableView();

    // Подключаем сигналы кнопок
    connect(btnRefreshTable, &QPushButton::clicked, this, [this]() {
        tableModel->select();
        });
    connect(btnFilterAll, &QPushButton::clicked, this, [this]() {
        applyFilter(-1);
        });
    connect(btnFilterRect, &QPushButton::clicked, this, [this]() {
        applyFilter(0);
        });
    connect(btnFilterEllipse, &QPushButton::clicked, this, [this]() {
        applyFilter(1);
        });
    connect(btnFilterPolygon, &QPushButton::clicked, this, [this]() {
        applyFilter(2);
        });

    // Двойной клик по строке таблицы → подсветить фигуру на сцене
    connect(tableView, &QTableView::doubleClicked, this, &MainWindow::onTableDoubleClicked);
    // Если в БД уже есть сохранённые фигуры (например, от предыдущего запуска),
// восстанавливаем их на сцене.

    QList<DatabaseManager::ShapeData> savedShapes = m_db->loadShapes();
    for (const auto& data : savedShapes) {
        ShapeType type = static_cast<ShapeType>(data.type);

        ShapeItem* shape = new ShapeItem(type, QPointF(data.x, data.y), QSizeF(80, 60));
        shape->setShapeId(data.id);
        scene->addItem(shape);

        // Регистрируем фигуру в карте 
        m_shapes[data.id] = shape;

        // Подключаем сигналы для загруженной фигуры 
        connect(shape, &ShapeItem::clicked, this, &MainWindow::onShapeClicked);
        connect(shape, &ShapeItem::positionChanged, this, [this, shape](int id, qreal x, qreal y) {
            m_db->updateShapePosition(shape->shapeId(), x, y);
            updateConnectionLines();
            });

        connect(shape, &ShapeItem::clicked, this, &MainWindow::onShapeClicked);
        connect(shape, &ShapeItem::rightClicked, this, &MainWindow::onShapeRightClicked);   

        if (data.id >= m_shapeCounter) {
            m_shapeCounter = data.id + 1;
        }
    }

    restoreConnections();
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
    //Клик по фигуре
    connect(shape, &ShapeItem::clicked, this, &MainWindow::onShapeClicked);
    // Правые клики по фигуре 
    connect(shape, &ShapeItem::rightClicked, this, &MainWindow::onShapeRightClicked);
    //Подключаем сигнал positionChanged к слоту
    connect(shape, &ShapeItem::positionChanged, this, [this, shape](int id, qreal x, qreal y) {
        m_db->updateShapePosition(shape->shapeId(), x, y);
        updateConnectionLines();
        });

    // Вызываем метод insertShape, который вставит запись в таблицу shapes
    // и вернёт автоматически сгенерированный ID.
    int shapeId = m_db->insertShape(type, x, y);

    // Сохраняем ID в объекте фигуры, чтобы потом можно было:
    // - удалить запись из БД при удалении фигуры со сцены
    // - обновить связи при соединении фигур
    shape->setShapeId(shapeId);
    //Запоминаем фигуру в карте по id 
    m_shapes[shapeId] = shape;
    // Увеличиваем счётчик — следующая фигура будет сдвинута ещё на 30px.
    m_shapeCounter++;

    // Отладочный вывод в консоль. Удобно, чтобы видеть, сколько фигур создали.
    qDebug() << "Added shape #" << m_shapeCounter << "type:" << static_cast<int>(type);
    tableModel->select();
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


//==============СВЯЗИ==============//
//Включение/выключение режима соединения 
void MainWindow::toggleConnectMode()
{
    // Считываем состояние кнопки напрямую (без параметра сигнала)
    m_connectMode = !m_connectMode;

    // Сбрасываем выбор, если пользователь вышел из режима на середине
    if (!m_connectMode) {
        m_firstSelectedId = -1;
        statusBar()->clearMessage();
    }
    else {
        statusBar()->showMessage("Режим соединения: кликните по первой фигуре");
    }
}

// Обработка клика по фигуре 
void MainWindow::onShapeClicked(int id)
{
    // В обычном режиме клики по фигурам ничего не делают
    if (!m_connectMode) return;

    // Фигура ещё не сохранена в БД (id = -1) — не с чем соединять
    if (id == -1) {
        qWarning() << "Shape not saved to DB yet, cannot connect";
        return;
    }

    if (m_firstSelectedId == -1) {
        // Первая фигура выбрана — запоминаем и просим вторую
        m_firstSelectedId = id;
        statusBar()->showMessage(
            QString("Выбрана фигура %1. Кликните по второй для соединения.").arg(id));
    }
    else {
        // Вторая фигура — пробуем соединить
        int id1 = m_firstSelectedId;
        int id2 = id;

        // Нельзя соединить фигуру саму с собой
        if (id1 == id2) {
            statusBar()->showMessage("Нельзя соединить фигуру с самой собой!");
            return;
        }

        // Проверяем, что связь не существует (иначе дубликат)
        if (connectionExists(id1, id2)) {
            statusBar()->showMessage("Такая связь уже существует!");
        }
        else {
            connectShapes(id1, id2);
        }

        // Сбрасываем выбор — готовы к следующей паре
        m_firstSelectedId = -1;
        statusBar()->showMessage("Связь создана! Выберите следующую пару.");
    }
}

// Проверка существования связи 
bool MainWindow::connectionExists(int id1, int id2)
{
    // Связь двусторонняя, поэтому проверяем оба порядка: (id1,id2) и (id2,id1)
    for (const auto& conn : m_connections) {
        if ((conn.from == id1 && conn.to == id2) ||
            (conn.from == id2 && conn.to == id1)) {
            return true;
        }
    }
    return false;
}

// Создание связи (линия + БД) 
void MainWindow::connectShapes(int id1, int id2)
{
    // Ищем объекты фигур по id, чтобы получить их центры
    if (!m_shapes.contains(id1) || !m_shapes.contains(id2)) {
        qWarning() << "Shape not found in map, cannot connect";
        return;
    }

    // Создаём линию на сцене. Координаты пока нулевые —
    // сразу пересчитаем через updateConnectionLines()
    QGraphicsLineItem* line = new QGraphicsLineItem();
    line->setPen(QPen(Qt::darkBlue, 2, Qt::SolidLine));
    scene->addItem(line);

    // Запоминаем связь в памяти
    Connection conn;
    conn.from = id1;
    conn.to = id2;
    conn.line = line;
    m_connections.append(conn);

    // Перерисовываем все линии (в т.ч. новую)
    updateConnectionLines();

    // Сохраняем в БД для ОБЕИХ фигур (связь двусторонняя)
    // Собираем актуальные списки связей из m_connections
    QList<int> conn1, conn2;
    for (const auto& c : m_connections) {
        if (c.from == id1) conn1.append(c.to);
        if (c.to == id1) conn1.append(c.from);
        if (c.from == id2) conn2.append(c.to);
        if (c.to == id2) conn2.append(c.from);
    }
    m_db->updateConnections(id1, conn1);
    m_db->updateConnections(id2, conn2);

    qDebug() << "Connected shapes" << id1 << "<->" << id2;
    tableModel->select();
}

// Пересчёт координат всех линий 
// Вызывается при каждом движении любой фигуры.
void MainWindow::updateConnectionLines()
{
    for (const auto& conn : m_connections) {
        // Находим обе фигуры
        ShapeItem* s1 = m_shapes.value(conn.from, nullptr);
        ShapeItem* s2 = m_shapes.value(conn.to, nullptr);
        if (!s1 || !s2) continue;   // фигура могла быть удалена

        // Линия идёт от центра к центру
        QPointF p1 = s1->center();
        QPointF p2 = s2->center();
        conn.line->setLine(p1.x(), p1.y(), p2.x(), p2.y());
    }
}

// Восстановление линий связей из БД при старте 
void MainWindow::restoreConnections()
{
    // Читаем все фигуры из БД (там уже есть поле connections)
    QList<DatabaseManager::ShapeData> savedShapes = m_db->loadShapes();

    // Используем QSet-подобную проверку через connectionExists,
    // чтобы не создать дубликат линии (связь хранится у обеих фигур!)
    for (const auto& data : savedShapes) {
        for (int connectedId : data.connections) {
            // Пропускаем, если линия уже нарисована (мы её увидели
            // со стороны второй фигуры)
            if (connectionExists(data.id, connectedId)) continue;

            // Проверяем, что обе фигуры реально есть на сцене
            if (!m_shapes.contains(data.id) || !m_shapes.contains(connectedId)) continue;

            // Создаём линию так же, как в connectShapes, но БЕЗ записи в БД
            // (она уже там есть — мы просто восстанавливаем визуал)
            QGraphicsLineItem* line = new QGraphicsLineItem();
            line->setPen(QPen(Qt::darkBlue, 2, Qt::SolidLine));
            scene->addItem(line);

            Connection conn;
            conn.from = data.id;
            conn.to = connectedId;
            conn.line = line;
            m_connections.append(conn);
        }
    }

    // Расставляем все восстановленные линии по центрам фигур
    updateConnectionLines();
    qDebug() << "Restored" << m_connections.size() << "connections";
}

// Обработка правого клика по фигуре 
void MainWindow::onShapeRightClicked(int id)
{
    if (id == -1) {
        qWarning() << "Shape not saved to DB yet, cannot delete";
        return;
    }
    if (!m_shapes.contains(id)) {
        qWarning() << "Shape not found in map:" << id;
        return;
    }

    QMenu menu;
    QAction* deleteAction = menu.addAction("Удалить фигуру");
    QAction* selected = menu.exec(QCursor::pos());

    if (selected == deleteAction) {
        // === ФИКС use-after-free ===
        // НЕ удаляем синхронно! menu.exec() блокирующий, и после его
        // возврата управление вернётся в mousePressEvent() того самого
        // ShapeItem, который мы удалим. Удаление сейчас = падение.
        // QTimer::singleShot(0, ...) откладывает вызов на следующий цикл
        // событий, когда стек mousePressEvent уже очищен.
        QTimer::singleShot(0, this, [this, id]() {
            deleteShapeWithConnections(id);
            });
    }
}
//Каскадное удаление фигуры и всех её связей
void MainWindow::deleteShapeWithConnections(int id)
{
    qDebug() << "Deleting shape" << id << "with all connections";

    // 1. Находим все связи, где участвует эта фигура
    QList<int> connectionsToRemove;  // индексы связей в m_connections
    QList<int> connectedShapeIds;    // id фигур, связанных с удаляемой

    for (int i = 0; i < m_connections.size(); ++i) {
        const Connection& conn = m_connections[i];
        if (conn.from == id || conn.to == id) {
            connectionsToRemove.append(i);

            // Запоминаем id второй фигуры (не удаляемой)
            int otherId = (conn.from == id) ? conn.to : conn.from;
            connectedShapeIds.append(otherId);
        }
    }

    // 2. Удаляем линии связей со сцены (в обратном порядке, чтобы индексы не сдвигались)
    for (int i = connectionsToRemove.size() - 1; i >= 0; --i) {
        int connIndex = connectionsToRemove[i];
        QGraphicsLineItem* line = m_connections[connIndex].line;

        // Удаляем линию со сцены
        if (line) {
            scene->removeItem(line);
            delete line;
        }

        // Удаляем связь из списка
        m_connections.removeAt(connIndex);
    }

    // 3. Обновляем поле connections у связанных фигур в БД
    for (int connectedId : connectedShapeIds) {
        // Собираем актуальный список связей для этой фигуры
        QList<int> currentConnections;
        for (const auto& conn : m_connections) {
            if (conn.from == connectedId) currentConnections.append(conn.to);
            if (conn.to == connectedId) currentConnections.append(conn.from);
        }

        // Сохраняем обновлённый список в БД
        m_db->updateConnections(connectedId, currentConnections);
    }

    // 4. Удаляем саму фигуру из БД
    m_db->deleteShape(id);

    // 5. Удаляем фигуру со сцены
    ShapeItem* shape = m_shapes.value(id, nullptr);
    if (shape) {
        scene->removeItem(shape);
        delete shape;
    }

    // 6. Удаляем фигуру из карты
    m_shapes.remove(id);

    qDebug() << "Shape" << id << "deleted successfully";
    statusBar()->showMessage(QString("Фигура %1 удалена").arg(id), 3000);
    tableModel->select();

}

// === ДОБАВЛЕНО: настройка таблицы с данными из БД ===
void MainWindow::setupTableView()
{
    // Создаём модель, связанную с таблицей shapes в БД
    tableModel = new QSqlTableModel(this, m_db->getDatabase());
    tableModel->setTable("shapes");

    // Настраиваем заголовки столбцов на русском
    tableModel->setHeaderData(0, Qt::Horizontal, "ID");
    tableModel->setHeaderData(1, Qt::Horizontal, "Тип");
    tableModel->setHeaderData(2, Qt::Horizontal, "Связи");
    tableModel->setHeaderData(3, Qt::Horizontal, "Количество");
    tableModel->setHeaderData(4, Qt::Horizontal, "X");
    tableModel->setHeaderData(5, Qt::Horizontal, "Y");

    // Загружаем данные
    tableModel->select();

    // Привязываем модель к представлению
    tableView->setModel(tableModel);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers); //не радактируем
    // Настраиваем ширину столбцов
    tableView->setColumnWidth(0, 50);   // ID
    tableView->setColumnWidth(1, 100);  // Тип
    tableView->setColumnWidth(2, 150);  // Связи
    tableView->setColumnWidth(3, 80);   // Количество
    tableView->setColumnWidth(4, 80);   // X
    tableView->setColumnWidth(5, 80);   // Y

    // Скрываем вертикальный заголовок (номера строк)
    tableView->verticalHeader()->setVisible(false);

    // Растягиваем последний столбец
    tableView->horizontalHeader()->setStretchLastSection(true);
}

void MainWindow::applyFilter(int type)
{
    // Сбрасываем фильтр
    tableModel->setFilter("");

    if (type >= 0) {
        // Устанавливаем фильтр: WHERE type = X
        tableModel->setFilter(QString("type = %1").arg(type));
    }

    // Перезагружаем данные
    tableModel->select();

    // Показываем сообщение в статус-баре
    QString filterName;
    switch (type) {
    case 0: filterName = "Прямоугольники"; break;
    case 1: filterName = "Эллипсы"; break;
    case 2: filterName = "Многоугольники"; break;
    default: filterName = "Все фигуры"; break;
    }
    statusBar()->showMessage(QString("Фильтр: %1 (%2 записей)").arg(filterName).arg(tableModel->rowCount()), 3000);
}

// Обработка двойного клика по строке таблицы 
// Логика: читаем ID фигуры из первой колонки -> переключаемся на вкладку
// "Граф" -> центрируем камеру на фигуре -> подсвечиваем её на 2 секунды.
void MainWindow::onTableDoubleClicked(const QModelIndex& index)
{
    // Первая колонка таблицы — это id фигуры
    int shapeId = tableModel->data(tableModel->index(index.row(), 0)).toInt();

    // Фигура могла быть удалена, а таблица ещё не обновлена — проверяем
    if (!m_shapes.contains(shapeId)) {
        statusBar()->showMessage(QString("Фигура %1 не найдена — обновите таблицу").arg(shapeId), 3000);
        return;
    }

    ShapeItem* shape = m_shapes[shapeId];

    // Переключаемся на вкладку с графикой — иначе центровка не видна
    tabWidget->setCurrentIndex(0);

    // centerOn() сдвигает сцену так, чтобы указанная точка оказалась
    // в центре окна view. Если фигура и так видна — почти ничего не
    // изменится, если она за пределами экрана — плавно приедет.
    view->centerOn(shape->center());

    // Подсветка: жёлтый цвет + толстая красная рамка
    shape->setHighlighted(true);

    // Через 2 секунды возвращаем обычный вид.
    // singleShot(2000, ...) — отложенный вызов, не блокирует UI.
    // Захватываем shape по значению (указатель) — объект жив,
    // т.к. он владеет scene.
    QTimer::singleShot(2000, this, [shape]() {
        shape->setHighlighted(false);
        });

    statusBar()->showMessage(QString("Перешли к фигуре ID: %1").arg(shapeId), 3000);
}