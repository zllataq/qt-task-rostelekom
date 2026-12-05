#include "shapedelegate.h"

#include <QPainter>
#include <QPolygonF>
#include <QApplication>
#include <QStyle>
#include <QAbstractItemView>
#include <QHelpEvent>
#include <QToolTip>
#include <QVariant>
#include <QColor>

// Конструктор делегата
ShapeDelegate::ShapeDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

// Отрисовка фигур в ячейке таблицы
void ShapeDelegate::paint(
    QPainter *painter,
    const QStyleOptionViewItem &option,
    const QModelIndex &index
) const
{
    // Получаем количество фигур
    int count = index.data(Qt::DisplayRole).toInt();

    // Получаем тип фигуры из второго столбца
    QString type =
        index.sibling(index.row(), 1)
            .data(Qt::DisplayRole).toString();

    // Определяем количество значков
    int iconCount = 0;

    if (count >= 1 && count <= 3)
    {
        iconCount = 1;
    }
    else if (count >= 4 && count <= 10)
    {
        iconCount = 2;
    }
    else if (count > 10)
    {
        iconCount = 3;
    }

    // Сохраняем настройки рисования
    painter->save();

    // Рисуем стандартный фон ячейки
    QStyleOptionViewItem cellOption(option);

    initStyleOption(&cellOption, index);

    // Убираем числовое значение из ячейки
    cellOption.text.clear();

    QStyle *style = cellOption.widget
        ? cellOption.widget->style()
        : QApplication::style();

    style->drawControl(
        QStyle::CE_ItemViewItem,
        &cellOption,
        painter,
        cellOption.widget
    );

    if (iconCount == 0)
    {
        painter->restore();
        return;
    }

    // Включаем сглаживание контуров
    painter->setRenderHint(
        QPainter::Antialiasing, true
    );

    // Ограничиваем рисование границами ячейки
    painter->setClipRect(option.rect);

    // Определяем доступную область
    QRect area =
        option.rect.adjusted(5, 3, -5, -3);

    // Расстояние между фигурами
    const double gap = 5.0;

    // Ширина одного значка
    double iconWidth = qMin(
        24.0,
        (area.width() - gap * (iconCount - 1))
            / iconCount
    );

    // Высота одного значка
    double iconHeight =
        qMin(18.0, double(area.height()));

    if (iconWidth <= 0 || iconHeight <= 0)
    {
        painter->restore();
        return;
    }

    // Общая ширина группы значков
    double totalWidth =
        iconCount * iconWidth
        + (iconCount - 1) * gap;

    // Центрируем значки по горизонтали
    double startX =
        area.x()
        + (area.width() - totalWidth) / 2.0;

    // Центрируем значки по вертикали
    double startY =
        area.y()
        + (area.height() - iconHeight) / 2.0;

    // Настройка контура фигур
    painter->setPen(
        QPen(QColor("#334155"), 1.2)
    );

    // Рисуем необходимое количество фигур
    for (int i = 0; i < iconCount; ++i)
    {
        double x =
            startX + i * (iconWidth + gap);

        QRectF rect(
            x, startY, iconWidth, iconHeight
        );

        // Отрисовка прямоугольника
        if (type == "Прямоугольник")
        {
            painter->setBrush(QColor("#93C5FD"));

            painter->drawRect(rect);
        }

        // Отрисовка эллипса
        else if (type == "Эллипс")
        {
            painter->setBrush(QColor("#86EFAC"));

            painter->drawEllipse(rect);
        }

        // Отрисовка многоугольника
        else if (type == "Многоугольник")
        {
            painter->setBrush(QColor("#FDE68A"));

            QPolygonF polygon;

            polygon
                << QPointF(
                    x + iconWidth / 2,
                    startY
                )

                << QPointF(
                    x + iconWidth,
                    startY + iconHeight * 0.4
                )

                << QPointF(
                    x + iconWidth * 0.8,
                    startY + iconHeight
                )

                << QPointF(
                    x + iconWidth * 0.2,
                    startY + iconHeight
                )

                << QPointF(
                    x,
                    startY + iconHeight * 0.4
                );

            painter->drawPolygon(polygon);
        }
    }

    // Восстанавливаем настройки рисования
    painter->restore();
}

// Рекомендуемый размер ячейки
QSize ShapeDelegate::sizeHint(
    const QStyleOptionViewItem &option,
    const QModelIndex &index
) const
{
    QSize size =
        QStyledItemDelegate::sizeHint(option, index);

    return QSize(
        qMax(size.width(), 90),
        qMax(size.height(), 28)
    );
}

// Подсказка с точным количеством фигур
bool ShapeDelegate::helpEvent(
    QHelpEvent *event,
    QAbstractItemView *view,
    const QStyleOptionViewItem &option,
    const QModelIndex &index
)
{
    if (event &&
        event->type() == QEvent::ToolTip &&
        index.isValid())
    {
        int count =
            index.data(Qt::DisplayRole).toInt();

        QToolTip::showText(
            event->globalPos(),
            QString("Количество фигур: %1")
                .arg(count),
            view
        );

        return true;
    }

    return QStyledItemDelegate::helpEvent(
        event, view, option, index
    );
}
