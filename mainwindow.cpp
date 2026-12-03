#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QGraphicsView>
#include <QGraphicsSimpleTextItem>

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
}

// Общий метод добавления фигур
void MainWindow::addShape(Shape *shape)
{
    int offset = ((shape->getId() - 1) % 8) * 35;

    shape->setPos(30 + offset, 30 + offset);

    scene->addItem(shape);

    // Отображение идентификатора на фигуре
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
