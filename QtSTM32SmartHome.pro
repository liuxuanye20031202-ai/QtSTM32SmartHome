QT += core gui widgets serialport sql charts

CONFIG += c++11

TARGET = QtSTM32SmartHome
TEMPLATE = app

SOURCES += \
    main.cpp \
    databasemanager.cpp \
    loginwindow.cpp \
    mainwindow.cpp \
    serialmanager.cpp \
    serialprotocol.cpp \
    stylehelper.cpp

HEADERS += \
    databasemanager.h \
    loginwindow.h \
    mainwindow.h \
    models.h \
    serialmanager.h \
    serialprotocol.h \
    stylehelper.h
