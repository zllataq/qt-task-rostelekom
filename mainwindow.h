#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QHash>
#include <QPointF>
#include <QSqlTableModel>

#include "shape.h"
#include "dbmanager.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    QGraphicsScene *scene;

    DbManager databaseManager;

    QSqlTableModel *model = nullptr;

    QHash<int, QPointF> savedPositions;

    void createShape(const QString &type);

    void addShape(Shape *shape, const QPointF &position);

    Shape *makeShape(const QString &type,
                     int id, int width, int height);

    void loadScene();

    void savePositions();

    // Настройка таблицы
    void setupTable();

    // Обновление данных таблицы
    void refreshTable();
};

#endif // MAINWINDOW_H
