QT       += core gui sql widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = Hospital
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += main.cpp mainwindow.cpp loginpage.cpp welcomepage.cpp patientpage.cpp patienteditpage.cpp \
    database.cpp registerdialog.cpp sexdelegate.cpp

HEADERS += mainwindow.h loginpage.h welcomepage.h patientpage.h patienteditpage.h \
    database.h registerdialog.h sexdelegate.h

FORMS += mainwindow.ui loginpage.ui welcomepage.ui patientpage.ui patienteditpage.ui \
    registerdialog.ui
