#ifndef CONNECTION_H
#define CONNECTION_H

#include <QGraphicsLineItem>

class Shape;

class Connection : public QGraphicsLineItem
{
private:
    Shape *first;
    Shape *second;

public:
    Connection(Shape *first, Shape *second);
    ~Connection() override;

    void updatePosition();

    bool connects(Shape *a, Shape *b) const;
};

#endif // CONNECTION_H
