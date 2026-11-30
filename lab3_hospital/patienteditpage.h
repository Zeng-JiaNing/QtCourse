#ifndef PATIENTEDITPAGE_H
#define PATIENTEDITPAGE_H

#include <QDate>
#include <QWidget>

namespace Ui {
class PatientEditPage;
}

// 编辑页收集到的一条患者数据，交给主窗口去写库
struct PatientRecord
{
    QString id;         // 新增时为空，修改时是原记录的 ID
    QString idCard;
    QString name;
    int     sex;        // 1=男 0=女
    QDate   dob;
    double  height;
    double  weight;
    QString phone;
};

class PatientEditPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientEditPage(QWidget *parent = nullptr);
    ~PatientEditPage();

    void prepareAdd();                              // 清空表单，准备新增
    bool prepareEdit(const QString &patientId);     // 从库里读出该患者填进表单

signals:
    void saveRequested(const PatientRecord &record);
    void cancelRequested();

private slots:
    void onSaveClicked();

private:
    Ui::PatientEditPage *ui;
    QString m_editingId;    // 非空表示正在修改，空表示新增
};

#endif // PATIENTEDITPAGE_H
