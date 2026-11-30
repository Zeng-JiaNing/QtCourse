#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QWidget>

namespace Ui {
class PatientPage;
}

class QSqlTableModel;

class PatientPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(QWidget *parent = nullptr);
    ~PatientPage();

    void refresh();                 // 清掉查询条件，重新从数据库取全部数据
    bool hasSelection() const;      // 表格里是否选中了一行
    QString currentPatientId() const;

signals:
    void addRequested();
    void editRequested();

private slots:
    void onSearch();
    void onClearSearch();
    void onDelete();

private:
    void setupModel();
    void updateCount();

    Ui::PatientPage *ui;
    QSqlTableModel  *m_model;
};

#endif // PATIENTPAGE_H
