#include "patientpage.h"
#include "ui_patientpage.h"
#include "sexdelegate.h"

#include <QHeaderView>
#include <QKeySequence>
#include <QMessageBox>
#include <QShortcut>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QVariant>

// 表格只许改“性别”这一列（自定义代理负责编辑），其他列要改请走“修改”页
class PatientTableModel : public QSqlTableModel
{
public:
    explicit PatientTableModel(QObject *parent = nullptr)
        : QSqlTableModel(parent) {}

    Qt::ItemFlags flags(const QModelIndex &index) const override
    {
        Qt::ItemFlags f = QSqlTableModel::flags(index);
        if (index.column() != 3)
            f &= ~Qt::ItemIsEditable;
        return f;
    }
};

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PatientPage)
    , m_model(nullptr)
{
    ui->setupUi(this);

    setupModel();

    connect(ui->btnSearch, &QPushButton::clicked, this, &PatientPage::onSearch);
    connect(ui->btnClear,  &QPushButton::clicked, this, &PatientPage::onClearSearch);
    connect(ui->editSearch, &QLineEdit::returnPressed, this, &PatientPage::onSearch);

    connect(ui->btnAdd,    &QPushButton::clicked, this, &PatientPage::addRequested);
    connect(ui->btnEdit,   &QPushButton::clicked, this, &PatientPage::editRequested);
    connect(ui->btnDelete, &QPushButton::clicked, this, &PatientPage::onDelete);

    // 双击某一行直接进入修改，和点“修改”按钮等价
    connect(ui->tablePatients, &QTableView::doubleClicked, this,
            [this](const QModelIndex &index) {
                if (index.isValid())
                    emit editRequested();
            });

    // 选中一行后按 Delete 键也能删除（同样会弹确认框）
    QShortcut *deleteShortcut = new QShortcut(QKeySequence::Delete, ui->tablePatients);
    connect(deleteShortcut, &QShortcut::activated, this, &PatientPage::onDelete);
}

PatientPage::~PatientPage()
{
    delete ui;
}

// QSqlTableModel 直接对着 Patient 表，表格自己会去数据库取数据；
// 设置中文表头、隐藏不需要的列，性别列挂上自定义代理
void PatientPage::setupModel()
{
    m_model = new PatientTableModel(this);
    m_model->setTable(QStringLiteral("Patient"));
    m_model->setEditStrategy(QSqlTableModel::OnFieldChange);
    m_model->setSort(9, Qt::DescendingOrder);   // 按创建时间倒序，新患者在上面
    m_model->select();

    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("身份证号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("性别"));
    m_model->setHeaderData(4, Qt::Horizontal, QStringLiteral("出生日期"));
    m_model->setHeaderData(5, Qt::Horizontal, QStringLiteral("身高(cm)"));
    m_model->setHeaderData(6, Qt::Horizontal, QStringLiteral("体重(kg)"));
    m_model->setHeaderData(7, Qt::Horizontal, QStringLiteral("手机号"));
    m_model->setHeaderData(8, Qt::Horizontal, QStringLiteral("年龄"));
    m_model->setHeaderData(9, Qt::Horizontal, QStringLiteral("创建时间"));

    ui->tablePatients->setModel(m_model);
    ui->tablePatients->setColumnHidden(0, true);    // 编号对用户没意义
    ui->tablePatients->setColumnHidden(9, true);    // 创建时间也不展示
    ui->tablePatients->setItemDelegateForColumn(3, new SexDelegate(this));
    ui->tablePatients->verticalHeader()->setDefaultSectionSize(32);

    // 按内容定宽，身份证、手机号这些长字段给足位置；最后一列自动撑满剩余
    QHeaderView *header = ui->tablePatients->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Interactive);
    ui->tablePatients->setColumnWidth(1, 170);      // 身份证号
    ui->tablePatients->setColumnWidth(2, 80);       // 姓名
    ui->tablePatients->setColumnWidth(3, 55);       // 性别
    ui->tablePatients->setColumnWidth(4, 110);      // 出生日期
    ui->tablePatients->setColumnWidth(5, 90);       // 身高
    ui->tablePatients->setColumnWidth(6, 90);       // 体重
    ui->tablePatients->setColumnWidth(7, 130);      // 手机号
    ui->tablePatients->setColumnWidth(8, 70);       // 年龄
    header->setStretchLastSection(true);

    updateCount();
}

void PatientPage::updateCount()
{
    const int count = m_model->rowCount();
    if (count == 0 && !ui->editSearch->text().trimmed().isEmpty())
        ui->labelCount->setText(QStringLiteral("共 0 条记录（没有找到匹配的患者）"));
    else
        ui->labelCount->setText(QStringLiteral("共 %1 条记录").arg(count));
}

void PatientPage::refresh()
{
    ui->editSearch->clear();
    m_model->setFilter(QString());
    m_model->select();
    updateCount();
}

bool PatientPage::hasSelection() const
{
    return ui->tablePatients->currentIndex().isValid();
}

QString PatientPage::currentPatientId() const
{
    const QModelIndex index = ui->tablePatients->currentIndex();
    if (!index.isValid())
        return QString();
    return m_model->data(m_model->index(index.row(), 0)).toString();
}

// 查询：把关键字拼进 WHERE，姓名、身份证、手机号任一项包含即命中；
// 交给数据库做 LIKE，不用把所有数据拉到内存里再过滤
void PatientPage::onSearch()
{
    QString keyword = ui->editSearch->text().trimmed();
    if (keyword.isEmpty()) {
        onClearSearch();
        return;
    }
    keyword.replace(QLatin1Char('\''), QLatin1String("''"));   // 防止单引号把 SQL 拼坏

    m_model->setFilter(QStringLiteral(
        "NAME LIKE '%%1%' OR ID_CARD LIKE '%%1%' OR MOBILEPHONE LIKE '%%1%'")
        .arg(keyword));
    m_model->select();
    updateCount();
}

void PatientPage::onClearSearch()
{
    ui->editSearch->clear();
    m_model->setFilter(QString());
    m_model->select();
    updateCount();
}

// 删除：先确认，再按 ID 删；成功后才刷新，失败给数据库原始报错
void PatientPage::onDelete()
{
    const QModelIndex index = ui->tablePatients->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选中要删除的患者。"));
        return;
    }

    const QString id   = m_model->data(m_model->index(index.row(), 0)).toString();
    const QString name = m_model->data(m_model->index(index.row(), 2)).toString();

    QMessageBox::StandardButton choice = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除患者“%1”吗？\n删除后无法恢复。").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (choice != QMessageBox::Yes)
        return;

    QSqlQuery del;
    del.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    del.addBindValue(id);
    if (!del.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("数据库错误：") + del.lastError().text());
        return;
    }

    refresh();
}
