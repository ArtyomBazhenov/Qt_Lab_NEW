#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>

class DatabaseManager : public QObject {
    Q_OBJECT

public:
    explicit DatabaseManager(const QString& dbPath = "shapes.sqlite",
        QObject* parent = nullptr);
    ~DatabaseManager();

    bool isConnected() const;

private:
    void createTable();
    QSqlDatabase m_database;
};