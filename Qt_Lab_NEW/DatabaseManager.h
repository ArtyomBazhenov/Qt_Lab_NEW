#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QList>

#include "TypeShapeItem.h"

class DatabaseManager : public QObject {
    Q_OBJECT

public:
    explicit DatabaseManager(const QString& dbPath = "shapes.sqlite",
        QObject* parent = nullptr);
    ~DatabaseManager();

    bool isConnected() const;
    // Вставляет новую фигуру в БД и возвращает её ID (автоматически сгенерированный SQLite).
// Принимает тип фигуры (enum ShapeType).
// Возвращает ID записи или -1 в случае ошибки.
    int insertShape(ShapeType type);

    // Загружает все фигуры из БД.
    // Возвращает список структур ShapeData, где каждая структура содержит:
    // - id: уникальный идентификатор из БД
    // - type: тип фигуры (0=прямоугольник, 1=эллипс, 2=многоугольник)
    // - count: количество фигур этого типа (для будущего использования)
    struct ShapeData {
        int id;
        int type;
        int count;
    };
    QList<ShapeData> loadShapes();
private:
    void createTable();
    QSqlDatabase m_database;
};