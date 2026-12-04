#ifndef SHAPE_H
#define SHAPE_H

#include <QGraphicsPathItem>
#include <QString>
#include <QList>
#include <QVariant>

class Connection;

class Shape : public QGraphicsPathItem
{
    friend class Connection;

private:
    int id;
    int width;
    int height;

    // Список связей фигуры
    QList<Connection*> connections;

protected:
    QVariant itemChange(
        GraphicsItemChange change,
        const QVariant &value
    ) override;

public:
    Shape(int id, int width, int height);

    ~Shape() override;

    int getId() const;
    int getWidth() const;
    int getHeight() const;

    virtual QString getType() const = 0;
};

class Rectangle : public Shape
{
public:
    Rectangle(int id, int width, int height);
    QString getType() const override;
};

class Ellipse : public Shape
{
public:
    Ellipse(int id, int width, int height);
    QString getType() const override;
};

class Polygon : public Shape
{
public:
    Polygon(int id, int width, int height);
    QString getType() const override;
};

#endif // SHAPE_H
