#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"
#include "shapedelegate.h"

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
#include <QComboBox>
#include <QStringList>
#include <QSignalBlocker>
#include <QItemSelectionModel>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QSizePolicy>
#include <QTransform>
#include <QColorDialog>
#include <QColor>
#include <QBrush>
#include <limits>

// Конструктор главного окна
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Создание графической сцены
    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 750, 450);

    ui->graphicsView->setScene(scene);

    ui->graphicsView->setRenderHint(
        QPainter::Antialiasing
    );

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

    // Настройка интерфейса и фильтров
    setupFilters();

    // Графический делегат
    ui->tableView->setItemDelegateForColumn(
        3, new ShapeDelegate(ui->tableView)
    );

    // Высота строк таблицы
    ui->tableView->verticalHeader()
        ->setDefaultSectionSize(30);

    // Создание прямоугольника
    connect(
        ui->rectangleButton,
        &QPushButton::clicked,
        this,
        [this]()
    {
        createShape("Прямоугольник");
    });

    // Создание эллипса
    connect(
        ui->ellipseButton,
        &QPushButton::clicked,
        this,
        [this]()
    {
        createShape("Эллипс");
    });

    // Создание многоугольника
    connect(
        ui->polygonButton,
        &QPushButton::clicked,
        this,
        [this]()
    {
        createShape("Многоугольник");
    });

    // Соединение фигур
    connect(
        ui->connectButton,
        &QPushButton::clicked,
        this,
        [this]()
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
                first->getId(),
                second->getId()))
        {
            QMessageBox::warning(
                this,
                "Ошибка",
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

    // Удаление фигур через графическую сцену
    connect(
        ui->deleteButton,
        &QPushButton::clicked,
        this,
        [this]()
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
                    this,
                    "Ошибка",
                    "Не удалось удалить фигуру"
                );
            }
        }
    });

    // Сохранение изменённых координат
    connect(
        scene,
        &QGraphicsScene::changed,
        this,
        [this]()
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
    {
        return new Rectangle(id, width, height);
    }

    if (type == "Эллипс")
    {
        return new Ellipse(id, width, height);
    }

    if (type == "Многоугольник")
    {
        return new Polygon(id, width, height);
    }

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
            this,
            "Ошибка",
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
            QString::number(shape->getId()),
            shape
        );

    QRectF bounds = label->boundingRect();

    label->setPos(
        (shape->getWidth() - bounds.width()) / 2,
        (shape->getHeight() - bounds.height()) / 2
    );

    label->setAcceptedMouseButtons(Qt::NoButton);

    // Настройка контрастного цвета номера
    applyShapeColor(shape, shape->brush().color());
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
                    id,
                    position.x(),
                    position.y()))
            {
                savedPositions[id] = position;
            }
            else
            {
                statusBar()->showMessage(
                    "Ошибка сохранения координат",
                    5000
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

    // Загрузка фигур и их цветов
    if (!query.exec(
        "SELECT id, type, width, height, x, y, color "
        "FROM shapes ORDER BY id"
    ))
    {
        qDebug() << query.lastError().text();

        QMessageBox::warning(
            this,
            "Ошибка",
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

        QString savedColor =
            query.value(6).toString();

        Shape *shape = makeShape(
            type, id, width, height
        );

        if (shape)
        {
            addShape(shape, QPointF(x, y));

            // Восстановление индивидуального цвета
            QColor color(savedColor);

            if (color.isValid())
            {
                applyShapeColor(shape, color);
            }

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
            this,
            "Ошибка",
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
                "Ошибка обновления таблицы",
                5000
            );
        }
    }
}

// Настройка интерфейса и фильтров
void MainWindow::setupFilters()
{
    // Основная вертикальная компоновка
    QVBoxLayout *mainLayout =
        new QVBoxLayout(centralWidget());

    mainLayout->setContentsMargins(
        12, 12, 12, 12
    );

    mainLayout->setSpacing(10);

    // Группа управления фигурами
    QGroupBox *shapeGroup =
        new QGroupBox(
            "Управление фигурами", this
        );

    QVBoxLayout *shapeLayout =
        new QVBoxLayout(shapeGroup);

    // Кнопки создания фигур
    QHBoxLayout *buttonsLayout =
        new QHBoxLayout;

    buttonsLayout->addWidget(
        ui->rectangleButton
    );

    buttonsLayout->addWidget(
        ui->ellipseButton
    );

    buttonsLayout->addWidget(
        ui->polygonButton
    );

    shapeLayout->addLayout(buttonsLayout);

    // Размеры фигур и управление связями
    QHBoxLayout *sizeLayout =
        new QHBoxLayout;

    sizeLayout->addWidget(ui->label);
    sizeLayout->addWidget(ui->widthSpinBox);

    sizeLayout->addWidget(ui->label_2);
    sizeLayout->addWidget(ui->heightSpinBox);

    sizeLayout->addStretch();

    ui->deleteButton->setText(
        "Удалить со сцены"
    );

    sizeLayout->addWidget(ui->connectButton);
    sizeLayout->addWidget(ui->deleteButton);

    shapeLayout->addLayout(sizeLayout);

    // ========================================
    // ВЫБОР ЦВЕТА И МАСШТАБИРОВАНИЕ
    // ========================================

    QHBoxLayout *zoomLayout =
        new QHBoxLayout;

    // Кнопка изменения цвета
    QPushButton *colorButton =
        new QPushButton("Изменить цвет");

    colorButton->setToolTip(
        "Изменить цвет выбранной фигуры"
    );

    zoomLayout->addWidget(colorButton);

    zoomLayout->addStretch();

    // Кнопки масштабирования
    QPushButton *zoomInButton =
        new QPushButton("+");

    QPushButton *zoomOutButton =
        new QPushButton("-");

    QPushButton *resetZoomButton =
        new QPushButton("100%");

    zoomInButton->setFixedWidth(40);
    zoomOutButton->setFixedWidth(40);
    resetZoomButton->setFixedWidth(75);

    zoomInButton->setToolTip(
        "Увеличить масштаб"
    );

    zoomOutButton->setToolTip(
        "Уменьшить масштаб"
    );

    resetZoomButton->setToolTip(
        "Сбросить масштаб"
    );

    zoomLayout->addWidget(
        new QLabel("Масштаб:")
    );

    zoomLayout->addWidget(zoomOutButton);
    zoomLayout->addWidget(resetZoomButton);
    zoomLayout->addWidget(zoomInButton);

    shapeLayout->addLayout(zoomLayout);

    // Масштабирование относительно центра
    ui->graphicsView->setTransformationAnchor(
        QGraphicsView::AnchorViewCenter
    );

    // Функция установки масштаба
    auto setZoom =
        [this, resetZoomButton,
         zoomInButton, zoomOutButton](int percent)
    {
        percent = qBound(25, percent, 250);

        double factor = percent / 100.0;

        ui->graphicsView->setTransform(
            QTransform::fromScale(factor, factor)
        );

        resetZoomButton->setText(
            QString("%1%").arg(percent)
        );

        // Блокировка кнопок на границах масштаба
        zoomInButton->setEnabled(percent < 250);
        zoomOutButton->setEnabled(percent > 25);
    };

    // Увеличение масштаба
    connect(
        zoomInButton,
        &QPushButton::clicked,
        this,
        [this, setZoom]()
    {
        int current = qRound(
            ui->graphicsView->transform().m11()
            * 100
        );

        setZoom(current + 25);
    });

    // Уменьшение масштаба
    connect(
        zoomOutButton,
        &QPushButton::clicked,
        this,
        [this, setZoom]()
    {
        int current = qRound(
            ui->graphicsView->transform().m11()
            * 100
        );

        setZoom(current - 25);
    });

    // Возвращение к исходному масштабу
    connect(
        resetZoomButton,
        &QPushButton::clicked,
        this,
        [setZoom]()
    {
        setZoom(100);
    });

    // Начальный масштаб
    setZoom(100);

    // Подключение кнопки изменения цвета
    connect(
        colorButton,
        &QPushButton::clicked,
        this,
        &MainWindow::changeShapeColor
    );

    // ========================================
    // ГРАФИЧЕСКАЯ СЦЕНА И ТАБЛИЦА
    // ========================================

    mainLayout->addWidget(shapeGroup);

    // Разделитель сцены и таблицы
    QSplitter *splitter =
        new QSplitter(Qt::Vertical, this);

    splitter->addWidget(ui->graphicsView);

    ui->graphicsView->setMinimumHeight(140);

    // Нижняя часть интерфейса
    QWidget *tablePanel = new QWidget;

    QVBoxLayout *tableLayout =
        new QVBoxLayout(tablePanel);

    tableLayout->setContentsMargins(
        0, 0, 0, 0
    );

    // Группа фильтров
    QGroupBox *filterGroup =
        new QGroupBox("Фильтрация данных");

    QVBoxLayout *filterLayout =
        new QVBoxLayout(filterGroup);

    // Фильтр по идентификатору
    QSpinBox *idFilter = new QSpinBox;

    idFilter->setRange(
        0, std::numeric_limits<int>::max()
    );

    idFilter->setSpecialValueText("Все");
    idFilter->setValue(0);
    idFilter->setMinimumWidth(110);

    // Фильтр по типу фигуры
    QComboBox *typeFilter = new QComboBox;

    typeFilter->addItem("Все");
    typeFilter->addItem("Прямоугольник");
    typeFilter->addItem("Эллипс");
    typeFilter->addItem("Многоугольник");

    // Фильтр по точному количеству
    QSpinBox *countFilter = new QSpinBox;

    countFilter->setRange(
        0, std::numeric_limits<int>::max()
    );

    countFilter->setSpecialValueText("Все");
    countFilter->setValue(0);
    countFilter->setMinimumWidth(110);

    // Фильтр по диапазону количества
    QComboBox *rangeFilter = new QComboBox;

    rangeFilter->addItem("Все");
    rangeFilter->addItem("От 1 до 3");
    rangeFilter->addItem("От 4 до 10");
    rangeFilter->addItem("Более 10");

    // Кнопка сброса фильтров
    QPushButton *resetButton =
        new QPushButton("Сбросить фильтры");

    // Первая строка фильтров
    QHBoxLayout *firstRow =
        new QHBoxLayout;

    firstRow->addWidget(
        new QLabel("ID:")
    );

    firstRow->addWidget(idFilter);

    firstRow->addWidget(
        new QLabel("Тип:")
    );

    firstRow->addWidget(typeFilter, 1);

    filterLayout->addLayout(firstRow);

    // Вторая строка фильтров
    QHBoxLayout *secondRow =
        new QHBoxLayout;

    secondRow->addWidget(
        new QLabel("Количество:")
    );

    secondRow->addWidget(countFilter);

    secondRow->addWidget(
        new QLabel("Диапазон:")
    );

    secondRow->addWidget(rangeFilter, 1);

    secondRow->addWidget(resetButton);

    filterLayout->addLayout(secondRow);

    tableLayout->addWidget(filterGroup);

    // Добавление таблицы
    tableLayout->addWidget(
        ui->tableView, 1
    );

    ui->tableView->setMinimumHeight(100);

    // Кнопка удаления через таблицу
    QPushButton *deleteTableButton =
        new QPushButton("Удалить из таблицы");

    QHBoxLayout *bottomLayout =
        new QHBoxLayout;

    bottomLayout->addStretch();

    bottomLayout->addWidget(
        deleteTableButton
    );

    tableLayout->addLayout(bottomLayout);

    // Размещаем нижнюю часть
    splitter->addWidget(tablePanel);

    splitter->setChildrenCollapsible(false);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(splitter, 1);

    // Скрываем дополнительную нумерацию строк
    ui->tableView->verticalHeader()->hide();

    // Минимальный размер окна
    setMinimumSize(780, 560);

    // ========================================
    // ФИЛЬТРАЦИЯ ДАННЫХ
    // ========================================

    auto applyFilters =
        [this, idFilter, typeFilter,
         countFilter, rangeFilter]()
    {
        if (!model)
            return;

        QStringList conditions;

        // Фильтр по ID
        if (idFilter->value() > 0)
        {
            conditions.append(
                QString("id = %1")
                    .arg(idFilter->value())
            );
        }

        // Фильтр по типу
        if (typeFilter->currentIndex() > 0)
        {
            conditions.append(
                QString("type = '%1'")
                    .arg(typeFilter->currentText())
            );
        }

        // Фильтр по точному количеству
        if (countFilter->value() > 0)
        {
            conditions.append(
                QString("type_count = %1")
                    .arg(countFilter->value())
            );
        }

        // Фильтр по диапазону
        switch (rangeFilter->currentIndex())
        {
        case 1:
            conditions.append(
                "type_count BETWEEN 1 AND 3"
            );
            break;

        case 2:
            conditions.append(
                "type_count BETWEEN 4 AND 10"
            );
            break;

        case 3:
            conditions.append(
                "type_count > 10"
            );
            break;

        default:
            break;
        }

        // Объединение условий
        model->setFilter(
            conditions.join(" AND ")
        );

        if (model->lastError().isValid())
        {
            qDebug() << model->lastError().text();

            statusBar()->showMessage(
                "Ошибка фильтрации",
                5000
            );
        }
    };

    // Подключение фильтра по ID
    connect(
        idFilter,
        QOverload<int>::of(
            &QSpinBox::valueChanged
        ),
        this,
        applyFilters
    );

    // Подключение фильтра по типу
    connect(
        typeFilter,
        QOverload<int>::of(
            &QComboBox::currentIndexChanged
        ),
        this,
        applyFilters
    );

    // Подключение фильтра по количеству
    connect(
        countFilter,
        QOverload<int>::of(
            &QSpinBox::valueChanged
        ),
        this,
        applyFilters
    );

    // Подключение фильтра по диапазону
    connect(
        rangeFilter,
        QOverload<int>::of(
            &QComboBox::currentIndexChanged
        ),
        this,
        applyFilters
    );

    // Сброс всех фильтров
    connect(
        resetButton,
        &QPushButton::clicked,
        this,
        [idFilter, typeFilter, countFilter,
         rangeFilter, applyFilters]()
    {
        QSignalBlocker blockId(idFilter);

        QSignalBlocker blockType(typeFilter);

        QSignalBlocker blockCount(countFilter);

        QSignalBlocker blockRange(rangeFilter);

        idFilter->setValue(0);

        typeFilter->setCurrentIndex(0);

        countFilter->setValue(0);

        rangeFilter->setCurrentIndex(0);

        applyFilters();
    });

    // Удаление через таблицу
    connect(
        deleteTableButton,
        &QPushButton::clicked,
        this,
        &MainWindow::deleteSelectedRow
    );
}

// Удаление фигуры через таблицу
void MainWindow::deleteSelectedRow()
{
    if (!model ||
        !ui->tableView->selectionModel())
    {
        return;
    }

    // Получаем выбранную строку
    QModelIndexList selected =
        ui->tableView->selectionModel()
            ->selectedRows(0);

    if (selected.isEmpty())
    {
        QMessageBox::information(
            this,
            "Удаление фигуры",
            "Выберите строку в таблице"
        );

        return;
    }

    // Получаем ID фигуры
    int id =
        model->data(selected.first()).toInt();

    // Удаление записи из базы данных
    if (!databaseManager.removeShape(id))
    {
        QMessageBox::warning(
            this,
            "Ошибка",
            "Не удалось удалить фигуру"
        );

        return;
    }

    // Поиск соответствующей фигуры на сцене
    for (QGraphicsItem *item : scene->items())
    {
        Shape *shape =
            dynamic_cast<Shape*>(item);

        if (shape && shape->getId() == id)
        {
            delete shape;
            break;
        }
    }

    // Удаление сохранённых координат
    savedPositions.remove(id);

    // Обновление таблицы
    refreshTable();
}

// Изменение цвета выбранной фигуры
void MainWindow::changeShapeColor()
{
    QList<QGraphicsItem*> selected =
        scene->selectedItems();

    // Проверяем, что выбрана одна фигура
    if (selected.size() != 1)
    {
        QMessageBox::information(
            this,
            "Изменение цвета",
            "Выберите одну фигуру на сцене"
        );

        return;
    }

    Shape *shape =
        dynamic_cast<Shape*>(selected.first());

    if (!shape)
        return;

    // Диалог выбора цвета
    QColor color = QColorDialog::getColor(
        shape->brush().color(),
        this,
        "Выберите цвет фигуры"
    );

    // Если пользователь нажал «Отмена»
    if (!color.isValid())
        return;

    // Сохранение цвета в SQLite
    if (!databaseManager.updateColor(
            shape->getId(),
            color.name(QColor::HexRgb)))
    {
        QMessageBox::warning(
            this,
            "Ошибка",
            "Не удалось сохранить цвет фигуры"
        );

        return;
    }

    // Изменение цвета на сцене
    applyShapeColor(shape, color);

    statusBar()->showMessage(
        "Цвет фигуры успешно изменён",
        3000
    );
}

// Применение цвета к фигуре
void MainWindow::applyShapeColor(
    Shape *shape, const QColor &color)
{
    // Изменение заливки
    shape->setBrush(QBrush(color));

    // Определение яркости цвета
    double brightness =
        0.299 * color.red()
        + 0.587 * color.green()
        + 0.114 * color.blue();

    // Выбираем контрастный цвет идентификатора
    QColor textColor =
        brightness < 128
            ? QColor(Qt::white)
            : QColor(Qt::black);

    // Изменение цвета подписи внутри фигуры
    for (QGraphicsItem *item : shape->childItems())
    {
        QGraphicsSimpleTextItem *label =
            dynamic_cast<QGraphicsSimpleTextItem*>(
                item
            );

        if (label)
        {
            label->setBrush(QBrush(textColor));
        }
    }
}

// Деструктор главного окна
MainWindow::~MainWindow()
{
    disconnect(scene, nullptr, this, nullptr);

    // Сохранение последних изменений
    if (databaseManager.database().isOpen())
    {
        savePositions();
    }

    delete ui;
}
