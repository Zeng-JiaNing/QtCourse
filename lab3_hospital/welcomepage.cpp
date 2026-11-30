#include "welcomepage.h"
#include "ui_welcomepage.h"

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WelcomePage)
{
    ui->setupUi(this);

    connect(ui->btnPatient, &QPushButton::clicked,
            this, &WelcomePage::patientManagerRequested);
}

WelcomePage::~WelcomePage()
{
    delete ui;
}

void WelcomePage::setUserName(const QString &fullName)
{
    ui->labelUserInfo->setText(QStringLiteral("当前用户：%1　请选择要操作的模块").arg(fullName));
}
