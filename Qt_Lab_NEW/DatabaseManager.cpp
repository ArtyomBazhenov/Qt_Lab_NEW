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
    QString sql = R"(
        CREATE TABLE IF NOT EXISTS shapes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            type INTEGER NOT NULL,
            connections TEXT DEFAULT '',
            count INTEGER DEFAULT 0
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
int DatabaseManager::insertShape(ShapeType type)
{
    QSqlQuery query;

    // Подготавливаем SQL-запрос
    query.prepare("INSERT INTO shapes (type, connections, count) VALUES (:type, '', 1)");

    // Привязываем значение к параметру :type.
    // static_cast<int>(type) нужен, потому что enum class не конвертируется в int автоматически.
    query.bindValue(":type", static_cast<int>(type));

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
    // Выбираем id, type и count из таблицы
    if (!query.exec("SELECT id, type, count FROM shapes")) {
        qCritical() << "ERROR loading shapes:" << query.lastError().text();
        return shapes;
    }

    // Проходим по всем строкам результата
    while (query.next()) {
        ShapeData data;
        data.id = query.value(0).toInt();      // первая колонка — id
        data.type = query.value(1).toInt();    // вторая колонка — type
        data.count = query.value(2).toInt();   // третья колонка — count
        shapes.append(data);
    }

    qDebug() << "Loaded" << shapes.size() << "shapes from database";
    return shapes;
}