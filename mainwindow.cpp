#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"

#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QGraphicsView>
#include <QGraphicsSimpleTextItem>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Создание графической сцены
    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 750, 450);

    ui->graphicsView->setScene(scene);
    ui->graphicsView->setRenderHint(QPainter::Antialiasing);

    setWindowTitle("Графический редактор");

    // Создание прямоугольника
    connect(ui->rectangleButton, &QPushButton::clicked,
            this, [this]()
    {
        addShape(new Rectangle(
            nextId++,
            ui->widthSpinBox->value(),
            ui->heightSpinBox->value()
        ));
    });

    // Создание эллипса
    connect(ui->ellipseButton, &QPushButton::clicked,
            this, [this]()
    {
        addShape(new Ellipse(
            nextId++,
            ui->widthSpinBox->value(),
            ui->heightSpinBox->value()
        ));
    });

    // Создание многоугольника
    connect(ui->polygonButton, &QPushButton::clicked,
            this, [this]()
    {
        addShape(new Polygon(
            nextId++,
            ui->widthSpinBox->value(),
            ui->heightSpinBox->value()
        ));
    });

    // Соединение двух фигур
    connect(ui->connectButton, &QPushButton::clicked,
            this, [this]()
    {
        QList<QGraphicsItem*> selected =
            scene->selectedItems();

        if (selected.size() != 2)
        {
            QMessageBox::information(
                this,
                "Соединение фигур",
                "Выделите две фигуры"
            );
            return;
        }

        Shape *first =
            dynamic_cast<Shape*>(selected[0]);

        Shape *second =
            dynamic_cast<Shape*>(selected[1]);

        if (!first || !second)
            return;

        // Проверка существующих связей
        for (QGraphicsItem *item : scene->items())
        {
            Connection *connection =
                dynamic_cast<Connection*>(item);

            if (connection &&
                connection->connects(first, second))
            {
                return;
            }
        }

        // Создание связи
        scene->addItem(
            new Connection(first, second)
        );

        scene->clearSelection();
    });

    // Удаление выделенных фигур
    connect(ui->deleteButton, &QPushButton::clicked,
            this, [this]()
    {
        QList<QGraphicsItem*> selected =
            scene->selectedItems();

        if (selected.isEmpty())
        {
            QMessageBox::information(
                this,
                "Удаление фигур",
                "Выделите фигуру для удаления"
            );
            return;
        }

        for (QGraphicsItem *item : selected)
        {
            Shape *shape =
                dynamic_cast<Shape*>(item);

            if (shape)
                delete shape;
        }
    });
}

// Общий метод добавления фигур
void MainWindow::addShape(Shape *shape)
{
    int offset = ((shape->getId() - 1) % 8) * 35;

    shape->setPos(30 + offset, 30 + offset);

    scene->addItem(shape);

    // Отображение идентификатора
    QGraphicsSimpleTextItem *label =
        new QGraphicsSimpleTextItem(
            QString::number(shape->getId()), shape
        );

    QRectF bounds = label->boundingRect();

    label->setPos(
        (shape->getWidth() - bounds.width()) / 2,
        (shape->getHeight() - bounds.height()) / 2
    );

    label->setAcceptedMouseButtons(Qt::NoButton);
}

MainWindow::~MainWindow()
{
    delete ui;
}
