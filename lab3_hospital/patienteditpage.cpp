#include "patienteditpage.h"
#include "ui_patienteditpage.h"

#include <QMessageBox>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

PatientEditPage::PatientEditPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PatientEditPage)
{
    ui->setupUi(this);

    connect(ui->btnSave,   &QPushButton::clicked, this, &PatientEditPage::onSaveClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &PatientEditPage::cancelRequested);

    // 表单里任一行按回车都直接保存，不用再去点按钮
    connect(ui->editName,   &QLineEdit::returnPressed, this, &PatientEditPage::onSaveClicked);
    connect(ui->editIdCard, &QLineEdit::returnPressed, this, &PatientEditPage::onSaveClicked);
    connect(ui->editPhone,  &QLineEdit::returnPressed, this, &PatientEditPage::onSaveClicked);
}

PatientEditPage::~PatientEditPage()
{
    delete ui;
}

// 新增：除了 ID 由保存时生成，其余字段全部清空成默认值
void PatientEditPage::prepareAdd()
{
    m_editingId.clear();

    ui->labelPageTitle->setText(QStringLiteral("新增患者信息"));
    ui->editId->clear();
    ui->editId->setPlaceholderText(QStringLiteral("保存时自动生成"));
    ui->editName->clear();
    ui->editIdCard->clear();
    ui->comboSex->setCurrentIndex(0);
    ui->editDob->setDate(QDate(2000, 1, 1));
    ui->spinHeight->setValue(0);
    ui->spinWeight->setValue(0);
    ui->editPhone->clear();
    ui->editName->setFocus();
}

// 修改：从数据库把这条记录读出来回填，不依赖表格里可能过期的缓存
bool PatientEditPage::prepareEdit(const QString &patientId)
{
    QSqlQuery query;
    query.prepare(QStringLiteral(
        "SELECT ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE "
        "FROM Patient WHERE ID = ?"));
    query.addBindValue(patientId);
    if (!query.exec() || !query.next()) {
        QMessageBox::critical(this, QStringLiteral("读取失败"),
                              QStringLiteral("读取患者信息失败：") +
                              (query.lastError().isValid()
                                   ? query.lastError().text()
                                   : QStringLiteral("记录不存在")));
        return false;
    }

    m_editingId = patientId;

    ui->labelPageTitle->setText(QStringLiteral("编辑患者信息"));
    ui->editId->setText(patientId);
    ui->editId->setPlaceholderText(QString());
    ui->editIdCard->setText(query.value(0).toString());
    ui->editName->setText(query.value(1).toString());
    ui->comboSex->setCurrentIndex(query.value(2).toInt() == 1 ? 0 : 1);

    const QDate dob = query.value(3).toDate();
    ui->editDob->setDate(dob.isValid() ? dob : QDate(2000, 1, 1));
    ui->spinHeight->setValue(query.value(4).toDouble());
    ui->spinWeight->setValue(query.value(5).toDouble());
    ui->editPhone->setText(query.value(6).toString());

    ui->editName->setFocus();
    return true;
}

// 保存前在页面里把必要字段查一遍；真正写库交给主窗口
void PatientEditPage::onSaveClicked()
{
    const QString name   = ui->editName->text().trimmed();
    const QString idCard = ui->editIdCard->text().trimmed().toUpper();
    const QString phone  = ui->editPhone->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("保存失败"),
                             QStringLiteral("姓名是必填项，不能为空。"));
        ui->editName->setFocus();
        return;
    }

    // 18 位：前 17 位数字，最后一位数字或 X
    QRegularExpression idCardRule(QStringLiteral("^\\d{17}[\\dX]$"));
    if (!idCardRule.match(idCard).hasMatch()) {
        QMessageBox::warning(this, QStringLiteral("保存失败"),
                             QStringLiteral("身份证号必须是 18 位（最后一位可为 X）。"));
        ui->editIdCard->setFocus();
        return;
    }

    // 手机号可以不填；填了就必须是 1 开头的 11 位数字
    if (!phone.isEmpty()) {
        QRegularExpression phoneRule(QStringLiteral("^1\\d{10}$"));
        if (!phoneRule.match(phone).hasMatch()) {
            QMessageBox::warning(this, QStringLiteral("保存失败"),
                                 QStringLiteral("手机号格式不正确，应为 1 开头的 11 位数字。"));
            ui->editPhone->setFocus();
            return;
        }
    }

    PatientRecord record;
    record.id     = m_editingId;
    record.name   = name;
    record.idCard = idCard;
    record.sex    = (ui->comboSex->currentIndex() == 0) ? 1 : 0;
    record.dob    = ui->editDob->date();
    record.height = ui->spinHeight->value();
    record.weight = ui->spinWeight->value();
    record.phone  = phone;

    emit saveRequested(record);
}
