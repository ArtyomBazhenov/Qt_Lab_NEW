#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

DatabaseManager::DatabaseManager(const QString& dbPath, QObject* parent)
    : QObject(parent)
{
    m_database = QSqlDatabase::addDatabase("QSQLITE", "main_connection");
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
