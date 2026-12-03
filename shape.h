#ifndef SHAPE_H
#define SHAPE_H

#include <QGraphicsPathItem>
#include <QString>

// Абстрактный базовый класс фигуры
class Shape : public QGraphicsPathItem
{
private:
    int id;
    int width;
    int height;

public:
    Shape(int id, int width, int height);

    ~Shape() override = default;

    int getId() const;
    int getWidth() const;
    int getHeight() const;

    virtual QString getType() const = 0;
};

// Прямоугольник
class Rectangle : public Shape
{
public:
    Rectangle(int id, int width, int height);

    QString getType() const override;
};

// Эллипс
class Ellipse : public Shape
{
public:
    Ellipse(int id, int width, int height);

    QString getType() const override;
};

// Многоугольник
class Polygon : public Shape
{
public:
    Polygon(int id, int width, int height);

    QString getType() const override;
};

#endif // SHAPE_H
