#ifndef COMBOBOXDELEGATE_H
#define COMBOBOXDELEGATE_H

#include <QStyledItemDelegate>
#include <QPainter>

class ComboBoxDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt(option);
        initStyleOption(&opt, index);

        painter->save();

        if (opt.state & QStyle::State_Selected)
        {
            painter->fillRect(opt.rect, QColor("#0078d7"));
            opt.palette.setColor(QPalette::Text, Qt::white);
        } else if (opt.state & QStyle::State_MouseOver)
        {
            painter->fillRect(opt.rect, QColor("#cce7ff"));
            opt.palette.setColor(QPalette::Text, QColor("#000"));
        }else
        {
            painter->fillRect(opt.rect, QColor("#ffffff"));
        }

        QStyledItemDelegate::paint(painter, opt, index);
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override
    {
        QSize s = QStyledItemDelegate::sizeHint(option, index);
        s.setHeight(40);
        return s;
    }
};


#endif // COMBOBOXDELEGATE_H
