#include "shape.h"
#include "connection.h"
#include <QPainterPath>
#include <QPolygonF>
#include <QPen>
#include <QBrush>
#include <QColor>

// Конструктор базового класса
Shape::Shape(int id, int width, int height)
    : id(id), width(width), height(height)
{
    setPen(QPen(Qt::black, 1.5));

    // Разрешаем выделение и перемещение
    setFlag(QGraphicsItem::ItemIsSelectable);
    setFlag(QGraphicsItem::ItemIsMovable);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges);

    setToolTip(QString("ID: %1").arg(id));
}

int Shape::getId() const
{
    return id;
}

int Shape::getWidth() const
{
    return width;
}

int Shape::getHeight() const
{
    return height;
}

// Прямоугольник
Rectangle::Rectangle(int id, int width, int height)
    : Shape(id, width, height)
{
    QPainterPath path;
    path.addRect(0, 0, width, height);

    setPath(path);
    setBrush(QBrush(QColor("#93C5FD")));
}

QString Rectangle::getType() const
{
    return "Прямоугольник";
}

// Эллипс
Ellipse::Ellipse(int id, int width, int height)
    : Shape(id, width, height)
{
    QPainterPath path;
    path.addEllipse(0, 0, width, height);

    setPath(path);
    setBrush(QBrush(QColor("#86EFAC")));
}

QString Ellipse::getType() const
{
    return "Эллипс";
}

// Многоугольник
Polygon::Polygon(int id, int width, int height)
    : Shape(id, width, height)
{
    QPolygonF points;

    points << QPointF(width / 2.0, 0)
           << QPointF(width, height * 0.4)
           << QPointF(width * 0.8, height)
           << QPointF(width * 0.2, height)
           << QPointF(0, height * 0.4);

    QPainterPath path;
    path.addPolygon(points);
    path.closeSubpath();

    setPath(path);
    setBrush(QBrush(QColor("#FDE68A")));
}

QString Polygon::getType() const
{
    return "Многоугольник";
}

Shape::~Shape()
{
    while (!connections.isEmpty())
    {
        delete connections.first();
    }
}

QVariant Shape::itemChange(
    GraphicsItemChange change,
    const QVariant &value)
{
    if (change == ItemPositionHasChanged)
    {
        for (Connection *connection : connections)
        {
            connection->updatePosition();
        }
    }

    return QGraphicsPathItem::itemChange(change, value);
}
