#ifndef SEXDELEGATE_H
#define SEXDELEGATE_H

#include <QStyledItemDelegate>

// 性别列自定义代理：数据库里存 1/0，界面上要显示“男/女”，
// 并且双击单元格时用下拉框编辑，选完再把 1/0 写回模型
class SexDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit SexDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QWidget *createEditor(QWidget *parent,
                          const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor,
                              const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
};

#endif // SEXDELEGATE_H
