#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QList>

#include "TypeShapeItem.h"

class DatabaseManager : public QObject {
    Q_OBJECT

public:
    QSqlDatabase& getDatabase() { return m_database; }
    explicit DatabaseManager(const QString& dbPath = "shapes.sqlite", QObject* parent = nullptr);
    ~DatabaseManager();
    //Удаление фигуры из БД по Id
    void deleteShape(int id);

    bool isConnected() const;
    // Вставляет новую фигуру в БД и возвращает её ID (автоматически сгенерированный SQLite).
    // Принимает тип фигуры (enum ShapeType).
    // Возвращает ID записи или -1 в случае ошибки.
    int insertShape(ShapeType type, qreal x, qreal y);

    // Загружает все фигуры из БД.
    // Возвращает список структур ShapeData, где каждая структура содержит:
    // - id: уникальный идентификатор из БД
    // - type: тип фигуры (0=прямоугольник, 1=эллипс, 2=многоугольник)
    // - count: количество фигур этого типа (для будущего использования)
    struct ShapeData {
        int id;
        int type;
        int count;
        qreal x;
        qreal y;
        QList<int> connections;
    };
    QList<ShapeData> loadShapes();
    // Обновляет координаты фигуры в БД.
    // Вызывается из MainWindow, когда пользователь перетаскивает фигуру.
    // Принимает ID фигуры и новые координаты x, y.
    void updateShapePosition(int id, qreal x, qreal y);

    void updateConnections(int id, const QList<int>& connectedIds);
    // Хелперы для преобразования строки <-> список.
    // Сделаны статическими, потому что не зависят от состояния БД.
    static QString serializeConnections(const QList<int>& ids);
    static QList<int> parseConnections(const QString& str);
private:
    void createTable();
    QSqlDatabase m_database;
};