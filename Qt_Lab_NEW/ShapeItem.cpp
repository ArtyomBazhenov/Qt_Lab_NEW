#include "ShapeItem.h"
#include <QGraphicsSceneMouseEvent>
#include <QPen>
#include <QBrush>
#include "TypeShapeItem.h"

ShapeItem::ShapeItem(ShapeType type, const QPointF& pos,
    const QSizeF& size, QGraphicsItem* parent)
    : QObject(nullptr)         
    , QGraphicsItem(parent)     
    , m_type(type)
    , m_size(size)
    , m_id(-1)
    , m_isDragging(false)
{
    setPos(pos);
    setFlag(QGraphicsItem::ItemIsMovable, true);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
}

QRectF ShapeItem::boundingRect() const
{
    return QRectF(0, 0, m_size.width(), m_size.height());
}

// Рисование фигуры
void ShapeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    // Настраиваем кисть и перо
    QPen pen(Qt::black, 2);
    QBrush brush(Qt::lightGray);
    painter->setPen(pen);
    painter->setBrush(brush);

    // Рисуем в зависимости от типа
    switch (m_type) {
    case ShapeType::Rectangle:
        painter->drawRect(boundingRect());
        break;
    case ShapeType::Ellipse:
        painter->drawEllipse(boundingRect());
        break;
    case ShapeType::Polygon:
        // Многоугольник (треугольник для простоты)
        QPolygonF polygon;
        polygon << QPointF(0, m_size.height())
            << QPointF(m_size.width() / 2, 0)
            << QPointF(m_size.width(), m_size.height());
        painter->drawPolygon(polygon);
        break;
    }
}

// Начало перетаскивания
void ShapeItem::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    m_dragStartPos = event->pos();
    m_isDragging = true;

    emit clicked(m_id);
    QGraphicsItem::mousePressEvent(event);
}

// Во время перетаскивания
void ShapeItem::mouseMoveEvent(QGraphicsSceneMouseEvent* event)
{
    if (m_isDragging) {
        // Перемещаем фигуру
        setPos(pos() + event->pos() - m_dragStartPos);
    }
    QGraphicsItem::mouseMoveEvent(event);
}

// Конец перетаскивания
void ShapeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    m_isDragging = false;
    QGraphicsItem::mouseReleaseEvent(event);
}

// Изменение свойств фигуры
QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    // Qt передаёт нам тип изменения (change) и новое значение (value).
    // Нас интересует только изменение позиции — ItemPositionChange.
    if (change == ItemPositionChange && scene()) {
        // value содержит новую позицию (QPointF).
        // Извлекаем её через value.toPointF().
        QPointF newPos = value.toPointF();

        // Эмитируем сигнал, чтобы MainWindow знал о новой позиции.
        // m_id — это ID фигуры из БД (устанавливается через setShapeId).
        // Если m_id == -1, значит фигура ещё не сохранена в БД — сигнал не нужен.
        if (m_id != -1) {
            emit positionChanged(m_id, newPos.x(), newPos.y());
        }
    }

    // Обязательно вызываем базовую реализацию — иначе Qt не применит изменение.
    return QGraphicsItem::itemChange(change, value);
}
