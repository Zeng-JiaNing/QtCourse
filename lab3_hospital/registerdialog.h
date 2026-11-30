#ifndef REGISTERDIALOG_H
#define REGISTERDIALOG_H

#include <QDialog>

namespace Ui {
class RegisterDialog;
}

class RegisterDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RegisterDialog(QWidget *parent = nullptr);
    ~RegisterDialog();

    QString registeredUsername() const;

protected:
    // 点“注册”先进这里做校验，全部通过才真正关闭对话框
    void accept() override;

private:
    Ui::RegisterDialog *ui;
};

#endif // REGISTERDIALOG_H
