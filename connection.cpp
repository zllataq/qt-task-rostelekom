#include "connection.h"
#include "shape.h"
#include <QPen>
#include <QLineF>

Connection::Connection(Shape *first, Shape *second)
    : first(first), second(second)
{
    // Настройка внешнего вида линии
    setPen(QPen(Qt::darkGray, 2));

    // Располагаем линию позади фигур
    setZValue(-1);
    setAcceptedMouseButtons(Qt::NoButton);

    // Добавляем связь к обеим фигурам
    first->connections.append(this);
    second->connections.append(this);

    updatePosition();
}

Connection::~Connection()
{
    first->connections.removeAll(this);
    second->connections.removeAll(this);
}

void Connection::updatePosition()
{
    // Определяем центр первой фигуры
    QPointF p1 = first->mapToScene(
        first->boundingRect().center()
    );

    // Определяем центр второй фигуры
    QPointF p2 = second->mapToScene(
        second->boundingRect().center()
    );

    // Обновляем координаты линии
    setLine(QLineF(p1, p2));
}

bool Connection::connects(Shape *a, Shape *b) const
{
    return (first == a && second == b)
        || (first == b && second == a);
}
