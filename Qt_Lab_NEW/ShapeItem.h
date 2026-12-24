#pragma once

#include <QObject>
#include <QGraphicsItem>
#include <QPainter>
#include <QRectF>
#include <QPointF>
#include "TypeShapeItem.h"


class ShapeItem : public QObject, public QGraphicsItem
{
    Q_OBJECT

public:
    explicit ShapeItem(ShapeType type, const QPointF& pos,
        const QSizeF& size, QGraphicsItem* parent = nullptr);

    // Геттеры (понадобятся для БД)
    ShapeType shapeType() const { return m_type; }
    int shapeId() const { return m_id; }
    void setShapeId(int id) { m_id = id; }

    // Обязательные методы QGraphicsItem
    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
        QWidget* widget) override;

    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

    // Перетаскивание мышкой
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    QPointF center() const {
        return pos() + QPointF(m_size.width() / 2.0, m_size.height() / 2.0);
    }
    // Когда пользователь двойным кликом выбирает фигуру в таблице,
    // MainWindow включает подсветку, а через 2 секунды выключает.
    // paint() проверяет этот флаг и рисует жёлтым вместо серого.
    void setHighlighted(bool on) {
        m_isHighlighted = on;
        // update() перерисовывает фигуру. Без неё Qt не узнает,
        // что внешний вид изменился, и цвет не поменяется.
        update();
    }
signals:
    // Эмитируется из itemChange() при перетаскивании.
    // MainWindow подключается к нему и сохраняет координаты в БД.
    void positionChanged(int id, qreal x, qreal y);
    void clicked(int id);
    void rightClicked(int id);
private:
    ShapeType m_type;
    QSizeF m_size;
    int m_id;
    bool m_isHighlighted = false;
    // Для перетаскивания
    QPointF m_dragStartPos;
    bool m_isDragging;
};