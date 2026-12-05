#ifndef SHAPEDELEGATE_H
#define SHAPEDELEGATE_H

#include <QStyledItemDelegate>

class ShapeDelegate : public QStyledItemDelegate
{
public:
    explicit ShapeDelegate(QObject *parent = nullptr);

    // Отрисовка фигур в ячейке таблицы
    void paint(
        QPainter *painter,
        const QStyleOptionViewItem &option,
        const QModelIndex &index
    ) const override;

    // Рекомендуемый размер ячейки
    QSize sizeHint(
        const QStyleOptionViewItem &option,
        const QModelIndex &index
    ) const override;

    // Подсказка при наведении курсора
    bool helpEvent(
        QHelpEvent *event,
        QAbstractItemView *view,
        const QStyleOptionViewItem &option,
        const QModelIndex &index
    ) override;
};

#endif // SHAPEDELEGATE_H
