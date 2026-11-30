#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

namespace Ui {
class LoginPage;
}

class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);
    ~LoginPage();

    void clearInput();                          // 清空用户名和密码
    void clearPassword();                       // 只清密码，保留用户名
    void setUserNameField(const QString &name); // 注册成功后自动回填用户名
    void focusUserName();                       // 把焦点放到用户名框并全选
    void focusPassword();                       // 把焦点放到密码框并全选

signals:
    // 页面只负责收集输入，校验交给主窗口做
    void loginRequested(const QString &username, const QString &password);
    void registerRequested();

private slots:
    void onLoginClicked();

private:
    Ui::LoginPage *ui;
};

#endif // LOGINPAGE_H
