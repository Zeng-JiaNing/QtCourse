#include "sexdelegate.h"

#include <QApplication>
#include <QComboBox>
#include <QPainter>
#include <QStyle>

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

// 显示：把模型里的整数换成文字后再交给样式画，选中高亮等效果由样式负责
void SexDelegate::paint(QPainter *painter,
                        const QStyleOptionViewItem &option,
                        const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text = (index.data().toInt() == 1) ? QStringLiteral("男")
                                           : QStringLiteral("女");

    QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);
}

// 编辑：双击后弹出下拉框
QWidget *SexDelegate::createEditor(QWidget *parent,
                                   const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)

    QComboBox *editor = new QComboBox(parent);
    editor->addItem(QStringLiteral("男"), 1);   // 第二项参数是存回模型的真实值
    editor->addItem(QStringLiteral("女"), 0);
    return editor;
}

// 打开编辑器时，按当前单元格的值选中对应项
void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    int indexInCombo = combo->findData(index.data().toInt());
    combo->setCurrentIndex(indexInCombo < 0 ? 0 : indexInCombo);
}

// 关闭编辑器时，把下拉框存的 1/0 写回模型
void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    model->setData(index, combo->currentData());
}

void SexDelegate::updateEditorGeometry(QWidget *editor,
                                       const QStyleOptionViewItem &option,
                                       const QModelIndex &index) const
{
    Q_UNUSED(index)
    editor->setGeometry(option.rect);
}
