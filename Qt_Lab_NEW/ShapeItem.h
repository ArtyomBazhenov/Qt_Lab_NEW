#pragma once

#include <QGraphicsItem>
#include <QPainter>
#include <QRectF>
#include <QPointF>

// Перечисление типов фигур
enum class ShapeType {
    Rectangle,
    Ellipse,
    Polygon
};

// Класс фигуры, которую можно рисовать на сцене и перетаскивать мышкой
class ShapeItem : public QGraphicsItem
{
public:
    // Конструктор: тип фигуры, позиция, размер
    explicit ShapeItem(ShapeType type, const QPointF& pos, const QSizeF& size, QGraphicsItem* parent = nullptr);

    // Геттеры (понадобятся для БД)
    ShapeType shapeType() const { return m_type; }
    int shapeId() const { return m_id; }
    void setShapeId(int id) { m_id = id; }

    // Обязательные методы QGraphicsItem
    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    // Перетаскивание мышкой
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;

private:
    ShapeType m_type;
    QSizeF m_size;
    int m_id; // ID из БД (пока -1, потом присвоим при сохранении)

    // Для перетаскивания
    QPointF m_dragStartPos;
    bool m_isDragging;
};