#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"

#include <QHeaderView>
#include <QAbstractItemView>
#include <QTableView>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QGraphicsView>
#include <QGraphicsSimpleTextItem>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QStatusBar>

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

    // Подключение базы данных
    if (!databaseManager.initialize())
    {
        QMessageBox::critical(
            this, "Ошибка",
            "Не удалось подключить базу данных"
        );

        centralWidget()->setEnabled(false);
        return;
    }

    // Восстановление сохранённых фигур и связей
    loadScene();

    // Настройка таблицы
    setupTable();

    // Создание прямоугольника
    connect(ui->rectangleButton, &QPushButton::clicked,
            this, [this]()
    {
        createShape("Прямоугольник");
    });

    // Создание эллипса
    connect(ui->ellipseButton, &QPushButton::clicked,
            this, [this]()
    {
        createShape("Эллипс");
    });

    // Создание многоугольника
    connect(ui->polygonButton, &QPushButton::clicked,
            this, [this]()
    {
        createShape("Многоугольник");
    });

    // Соединение фигур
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

        // Проверка повторных связей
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

        // Сохранение связи в базе данных
        if (!databaseManager.insertConnection(
                first->getId(), second->getId()))
        {
            QMessageBox::warning(
                this, "Ошибка",
                "Не удалось сохранить связь"
            );
            return;
        }

        // Создание линии на сцене
        scene->addItem(
            new Connection(first, second)
        );

        scene->clearSelection();

        // Обновление таблицы
        refreshTable();
    });

    // Удаление фигур
    connect(ui->deleteButton, &QPushButton::clicked,
            this, [this]()
    {
        QList<QGraphicsItem*> selected =
            scene->selectedItems();

        if (selected.isEmpty())
        {
            QMessageBox::information(
                this, "Удаление фигур",
                "Выделите фигуру для удаления"
            );
            return;
        }

        for (QGraphicsItem *item : selected)
        {
            Shape *shape =
                dynamic_cast<Shape*>(item);

            if (!shape)
                continue;

            int id = shape->getId();

            // Удаление записи из базы данных
            if (databaseManager.removeShape(id))
            {
                savedPositions.remove(id);

                // Удаление фигуры и её линий
                delete shape;

                // Обновление таблицы
                refreshTable();
            }
            else
            {
                QMessageBox::warning(
                    this, "Ошибка",
                    "Не удалось удалить фигуру"
                );
            }
        }
    });

    // Сохранение изменённых координат
    connect(scene, &QGraphicsScene::changed,
            this, [this]()
    {
        savePositions();
    });
}

// Создание объекта нужного класса
Shape *MainWindow::makeShape(
    const QString &type,
    int id, int width, int height)
{
    if (type == "Прямоугольник")
        return new Rectangle(id, width, height);

    if (type == "Эллипс")
        return new Ellipse(id, width, height);

    if (type == "Многоугольник")
        return new Polygon(id, width, height);

    return nullptr;
}

// Создание и сохранение новой фигуры
void MainWindow::createShape(const QString &type)
{
    int width = ui->widthSpinBox->value();
    int height = ui->heightSpinBox->value();

    int offset = (savedPositions.size() % 8) * 35;

    double x = 30 + offset;
    double y = 30 + offset;

    // Добавление записи в SQLite
    int id = databaseManager.insertShape(
        type, width, height, x, y
    );

    if (id == -1)
    {
        QMessageBox::warning(
            this, "Ошибка",
            "Не удалось сохранить фигуру"
        );
        return;
    }

    Shape *shape = makeShape(
        type, id, width, height
    );

    if (shape)
    {
        addShape(shape, QPointF(x, y));

        // Обновление таблицы
        refreshTable();
    }
}

// Добавление фигуры на графическую сцену
void MainWindow::addShape(
    Shape *shape, const QPointF &position)
{
    shape->setPos(position);

    scene->addItem(shape);

    savedPositions.insert(
        shape->getId(), position
    );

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

// Сохранение координат перемещённых фигур
void MainWindow::savePositions()
{
    for (QGraphicsItem *item : scene->items())
    {
        Shape *shape =
            dynamic_cast<Shape*>(item);

        if (!shape)
            continue;

        int id = shape->getId();
        QPointF position = shape->pos();

        // Сохраняем только изменённые координаты
        if (savedPositions.value(id) != position)
        {
            if (databaseManager.updatePosition(
                    id, position.x(), position.y()))
            {
                savedPositions[id] = position;
            }
            else
            {
                statusBar()->showMessage(
                    "Ошибка сохранения координат", 5000
                );
            }
        }
    }
}

// Восстановление сцены из базы данных
void MainWindow::loadScene()
{
    QHash<int, Shape*> shapes;

    QSqlQuery query(databaseManager.database());

    // Загрузка фигур
    if (!query.exec(
        "SELECT id, type, width, height, x, y "
        "FROM shapes ORDER BY id"
    ))
    {
        qDebug() << query.lastError().text();

        QMessageBox::warning(
            this, "Ошибка",
            "Не удалось загрузить фигуры"
        );
        return;
    }

    while (query.next())
    {
        int id = query.value(0).toInt();
        QString type = query.value(1).toString();

        int width = query.value(2).toInt();
        int height = query.value(3).toInt();

        double x = query.value(4).toDouble();
        double y = query.value(5).toDouble();

        Shape *shape = makeShape(
            type, id, width, height
        );

        if (shape)
        {
            addShape(shape, QPointF(x, y));
            shapes.insert(id, shape);
        }
    }

    // Загрузка связей
    if (!query.exec(
        "SELECT first_id, second_id "
        "FROM connections"
    ))
    {
        qDebug() << query.lastError().text();

        QMessageBox::warning(
            this, "Ошибка",
            "Не удалось загрузить связи"
        );
        return;
    }

    while (query.next())
    {
        int firstId = query.value(0).toInt();
        int secondId = query.value(1).toInt();

        if (shapes.contains(firstId) &&
            shapes.contains(secondId))
        {
            scene->addItem(
                new Connection(
                    shapes.value(firstId),
                    shapes.value(secondId)
                )
            );
        }
    }
}

// Деструктор главного окна
MainWindow::~MainWindow()
{
    disconnect(scene, nullptr, this, nullptr);

    // Сохранение последних изменений
    if (databaseManager.database().isOpen())
        savePositions();

    delete ui;
}

// Настройка таблицы базы данных
void MainWindow::setupTable()
{
    // Создание модели
    model = new QSqlTableModel(
        this, databaseManager.database()
    );

    model->setTable("shape_overview");

    model->setSort(0, Qt::AscendingOrder);

    // Загрузка данных
    refreshTable();

    // Названия столбцов
    model->setHeaderData(
        0, Qt::Horizontal, "ID"
    );

    model->setHeaderData(
        1, Qt::Horizontal, "Тип фигуры"
    );

    model->setHeaderData(
        2, Qt::Horizontal, "Связи"
    );

    model->setHeaderData(
        3, Qt::Horizontal, "Количество"
    );

    model->setHeaderData(
        4, Qt::Horizontal, "Ширина"
    );

    model->setHeaderData(
        5, Qt::Horizontal, "Высота"
    );

    // Подключение модели к таблице
    ui->tableView->setModel(model);

    // Запрет ручного редактирования
    ui->tableView->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    // Выделение всей строки
    ui->tableView->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    // Выделение одной строки
    ui->tableView->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    // Автоматическая ширина столбцов
    ui->tableView->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    // Чередование цветов строк
    ui->tableView->setAlternatingRowColors(true);
}

// Обновление данных таблицы
void MainWindow::refreshTable()
{
    if (model)
    {
        if (!model->select())
        {
            qDebug() << model->lastError().text();

            statusBar()->showMessage(
                "Ошибка обновления таблицы", 5000
            );
        }
    }
}
