#include "dbmanager.h"

#include <QVariant>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>

DbManager::DbManager()
{
}

bool DbManager::initialize()
{
    // Подключение SQLite
    db = QSqlDatabase::addDatabase("QSQLITE");

    // Папка для хранения базы данных
    QString directory = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation
    );

    if (directory.isEmpty() || !QDir().mkpath(directory))
        return false;

    db.setDatabaseName(directory + "/shapes.db");

    // Открытие базы данных
    if (!db.open())
    {
        qDebug() << db.lastError().text();
        return false;
    }

    QSqlQuery query(db);

    // Включение внешних ключей
    if (!query.exec("PRAGMA foreign_keys = ON"))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Создание таблицы фигур
    if (!query.exec(
        "CREATE TABLE IF NOT EXISTS shapes ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "type TEXT NOT NULL, "
        "width INTEGER NOT NULL, "
        "height INTEGER NOT NULL, "
        "x REAL NOT NULL, "
        "y REAL NOT NULL, "
        "type_count INTEGER NOT NULL DEFAULT 1)"
    ))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Создание таблицы связей
    if (!query.exec(
        "CREATE TABLE IF NOT EXISTS connections ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "first_id INTEGER NOT NULL, "
        "second_id INTEGER NOT NULL, "
        "FOREIGN KEY(first_id) REFERENCES shapes(id) "
        "ON DELETE CASCADE, "
        "FOREIGN KEY(second_id) REFERENCES shapes(id) "
        "ON DELETE CASCADE, "
        "UNIQUE(first_id, second_id))"
    ))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Пересчёт количества при добавлении фигуры
    if (!query.exec(
        "CREATE TRIGGER IF NOT EXISTS count_after_insert "
        "AFTER INSERT ON shapes "
        "BEGIN "
        "UPDATE shapes SET type_count = "
        "(SELECT COUNT(*) FROM shapes "
        "WHERE type = NEW.type) "
        "WHERE type = NEW.type; "
        "END;"
    ))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Пересчёт количества при удалении фигуры
    if (!query.exec(
        "CREATE TRIGGER IF NOT EXISTS count_after_delete "
        "AFTER DELETE ON shapes "
        "BEGIN "
        "UPDATE shapes SET type_count = "
        "(SELECT COUNT(*) FROM shapes "
        "WHERE type = OLD.type) "
        "WHERE type = OLD.type; "
        "END;"
    ))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Представление для отображения фигур и связей
    if (!query.exec(
        "CREATE VIEW IF NOT EXISTS shape_overview AS "
        "SELECT s.id, s.type, "
        "COALESCE(("
        "SELECT GROUP_CONCAT("
        "CASE WHEN c.first_id = s.id "
        "THEN c.second_id ELSE c.first_id END, ', ') "
        "FROM connections c "
        "WHERE c.first_id = s.id "
        "OR c.second_id = s.id"
        "), '-') AS connected_ids, "
        "s.type_count, s.width, s.height "
        "FROM shapes s"
    ))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    // Проверяем наличие столбца color
    bool hasColor = false;

    if (!query.exec("PRAGMA table_info(shapes)"))
    {
        qDebug() << query.lastError().text();
        return false;
    }

    while (query.next())
    {
        if (query.value(1).toString() == "color")
        {
            hasColor = true;
            break;
        }
    }

    query.finish();

    // Добавляем новый столбец без удаления старых данных
    if (!hasColor)
    {
        if (!query.exec(
            "ALTER TABLE shapes ADD COLUMN color TEXT"
        ))
        {
            qDebug() << query.lastError().text();
            return false;
        }
    }

    qDebug() << "Database connected successfully";
    qDebug() << db.databaseName();

    return true;
}

QSqlDatabase DbManager::database() const
{
    return db;
}

// Добавление фигуры
int DbManager::insertShape(
    const QString &type,
    int width, int height,
    double x, double y)
{
    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO shapes (type, width, height, x, y) "
        "VALUES (?, ?, ?, ?, ?)"
    );

    query.addBindValue(type);
    query.addBindValue(width);
    query.addBindValue(height);
    query.addBindValue(x);
    query.addBindValue(y);

    if (!query.exec())
    {
        qDebug() << query.lastError().text();
        return -1;
    }

    return query.lastInsertId().toInt();
}

// Сохранение координат
bool DbManager::updatePosition(
    int id, double x, double y)
{
    QSqlQuery query(db);

    query.prepare(
        "UPDATE shapes SET x = ?, y = ? WHERE id = ?"
    );

    query.addBindValue(x);
    query.addBindValue(y);
    query.addBindValue(id);

    if (!query.exec())
    {
        qDebug() << query.lastError().text();
        return false;
    }

    return true;
}

// Добавление связи
bool DbManager::insertConnection(
    int firstId, int secondId)
{
    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO connections (first_id, second_id) "
        "VALUES (?, ?)"
    );

    query.addBindValue(qMin(firstId, secondId));
    query.addBindValue(qMax(firstId, secondId));

    if (!query.exec())
    {
        qDebug() << query.lastError().text();
        return false;
    }

    return true;
}

// Удаление фигуры
bool DbManager::removeShape(int id)
{
    QSqlQuery query(db);

    query.prepare(
        "DELETE FROM shapes WHERE id = ?"
    );

    query.addBindValue(id);

    if (!query.exec())
    {
        qDebug() << query.lastError().text();
        return false;
    }

    return true;
}

// Сохранение индивидуального цвета
bool DbManager::updateColor(
    int id, const QString &color)
{
    QSqlQuery query(db);

    query.prepare(
        "UPDATE shapes SET color = ? WHERE id = ?"
    );

    query.addBindValue(color);
    query.addBindValue(id);

    if (!query.exec())
    {
        qDebug() << query.lastError().text();
        return false;
    }

    return true;
}
