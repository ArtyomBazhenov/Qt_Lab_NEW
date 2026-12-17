#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

DatabaseManager::DatabaseManager(const QString& dbPath, QObject* parent)
    : QObject(parent)
{
    m_database = QSqlDatabase::addDatabase("QSQLITE");
    m_database.setDatabaseName(dbPath);

    if (!m_database.open()) {
        qCritical() << "ERROR open DB:" << m_database.lastError().text();
        return;
    }
    qDebug() << "OK: DB opened ->" << dbPath;
    createTable();
}

DatabaseManager::~DatabaseManager() {
    if (m_database.isOpen()) m_database.close();
}

bool DatabaseManager::isConnected() const {
    return m_database.isOpen();
}

void DatabaseManager::createTable() {
    QSqlQuery query;
    // === ДОБАВЛЕНО: колонки pos_x и pos_y для хранения координат фигуры ===
    // DEFAULT 0 — если фигура создана без координат (старые записи),
    // они получат значение 0 и отобразятся в левом верхнем углу.
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS shapes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            type INTEGER NOT NULL,
            connections TEXT DEFAULT '',
            count INTEGER DEFAULT 0,
            pos_x REAL DEFAULT 0,
            pos_y REAL DEFAULT 0
        )
    )";
    if (!query.exec(sql)) {
        qCritical() << "ERROR create table:" << query.lastError().text();
    }
    else {
        qDebug() << "OK: table 'shapes' ready";
    }
}

// Вставляет фигуру в таблицу shapes и возвращает её ID.
int DatabaseManager::insertShape(ShapeType type, qreal x, qreal y)
{
    QSqlQuery query;

    // Подготавливаем SQL-запрос
    query.prepare("INSERT INTO shapes (type, connections, count, pos_x, pos_y) " "VALUES (:type, '', 1, :x, :y)");

    // Привязываем значение к параметру :type.
    // static_cast<int>(type) нужен, потому что enum class не конвертируется в int автоматически.
    query.bindValue(":type", static_cast<int>(type));
    query.bindValue(":x", x); 
    query.bindValue(":y", y);
    // Выполняем запрос
    if (!query.exec()) {
        qCritical() << "ERROR inserting shape:" << query.lastError().text();
        return -1;
    }

    // Получаем ID последней вставленной записи.
    // lastInsertId() возвращает QVariant, который мы конвертируем в int.
    int id = query.lastInsertId().toInt();
    qDebug() << "Shape inserted with ID:" << id;

    return id;
}

// Загружает все фигуры из таблицы shapes.
QList<DatabaseManager::ShapeData> DatabaseManager::loadShapes()
{
    QList<ShapeData> shapes;

    QSqlQuery query;
    if (!query.exec("SELECT id, type, count, pos_x, pos_y, connections FROM shapes")) {
        qCritical() << "ERROR loading shapes:" << query.lastError().text();
        return shapes;
    }

    while (query.next()) {
        ShapeData data;
        data.id = query.value(0).toInt();
        data.type = query.value(1).toInt();
        data.count = query.value(2).toInt();
        data.x = query.value(3).toReal();    
        data.y = query.value(4).toReal();
        data.connections = parseConnections(query.value(5).toString());
        shapes.append(data);
    }

    qDebug() << "Loaded" << shapes.size() << "shapes from database";
    return shapes;
}

//Обновление координат фигуры в БД
void DatabaseManager::updateShapePosition(int id, qreal x, qreal y)
{
    QSqlQuery query;
    // UPDATE изменяет существующую запись. WHERE id = :id — условие,
    // чтобы обновить только нужную фигуру, а не все.
    query.prepare("UPDATE shapes SET pos_x = :x, pos_y = :y WHERE id = :id");
    query.bindValue(":x", x);
    query.bindValue(":y", y);
    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "ERROR updating shape position:" << query.lastError().text();
    }
    else {
        qDebug() << "Shape" << id << "moved to (" << x << "," << y << ")";
    }
}

// Сериализация списка id в строку "2,5,7"
QString DatabaseManager::serializeConnections(const QList<int>& ids)
{
    QStringList parts;
    for (int id : ids) {
        parts << QString::number(id);
    }
    // join склеивает элементы через запятую. Пустой список -> пустая строка.
    return parts.join(",");
}

// Обратное преобразование строки -> список id 
QList<int> DatabaseManager::parseConnections(const QString& str)
{
    QList<int> result;
    if (str.isEmpty()) return result;   // пустая строка = нет связей

    // split(',') разбивает "2,5,7" на ["2","5","7"]
    const QStringList parts = str.split(",", Qt::SkipEmptyParts);
    for (const QString& p : parts) {
        result.append(p.toInt());   // QString -> int
    }
    return result;
}

// Сохранение связей конкретной фигуры в БД 
void DatabaseManager::updateConnections(int id, const QList<int>& connectedIds)
{
    QSqlQuery query;
    // Обновляем только поле connections у строки с нужным id
    query.prepare("UPDATE shapes SET connections = :conn WHERE id = :id");
    query.bindValue(":conn", serializeConnections(connectedIds));
    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "ERROR updating connections:" << query.lastError().text();
    }
    else {
        qDebug() << "Shape" << id << "connections saved:"
            << serializeConnections(connectedIds);
    }
}

void DatabaseManager::deleteShape(int id)
{
    QSqlQuery query;
    query.prepare("DELETE FROM shapes WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "ERROR deleting shape:" << query.lastError().text();
    }
    else {
        qDebug() << "Shape" << id << "deleted from database";
    }
}