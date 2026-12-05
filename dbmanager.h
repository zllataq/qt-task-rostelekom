#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QSqlDatabase>
#include <QString>

class DbManager
{
private:
    QSqlDatabase db;

public:
    DbManager();

    bool initialize();
    QSqlDatabase database() const;

    int insertShape(const QString &type,
                    int width, int height,
                    double x, double y);

    bool updatePosition(int id, double x, double y);

    bool insertConnection(int firstId, int secondId);

    bool removeShape(int id);

    // Сохранение индивидуального цвета фигуры
    bool updateColor(int id, const QString &color);
};

#endif // DBMANAGER_H
