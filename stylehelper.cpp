#include "stylehelper.h"

#include <QApplication>
#include <QFont>

void StyleHelper::apply(QApplication &app)
{
    QFont font("Microsoft YaHei UI", 10);
    app.setFont(font);
    app.setStyleSheet(styleSheet());
}

QString StyleHelper::styleSheet()
{
    return QStringLiteral(R"(
        QWidget {
            background: #f5f7fb;
            color: #243042;
            font-family: "Microsoft YaHei UI";
        }
        QDialog#LoginWindow, QMainWindow#MainWindow {
            background: #f5f7fb;
        }
        QFrame#Card, QFrame#LoginCard, QFrame#Sidebar, QFrame#TopBar {
            background: #ffffff;
            border: 1px solid #e4e8ef;
            border-radius: 8px;
        }
        QLabel#Title {
            font-size: 24px;
            font-weight: 700;
            color: #1d2b3a;
        }
        QLabel#PageTitle {
            font-size: 22px;
            font-weight: 700;
            color: #1d2b3a;
        }
        QLabel#CardTitle {
            color: #708095;
            font-size: 13px;
        }
        QLabel#CardValue {
            color: #1d2b3a;
            font-size: 26px;
            font-weight: 700;
        }
        QLabel#Muted {
            color: #7f8fa4;
        }
        QLabel#GoodBadge {
            background: #e8f7f2;
            color: #168b6a;
            border-radius: 8px;
            padding: 5px 10px;
            font-weight: 600;
        }
        QLabel#WarnBadge {
            background: #fff0f0;
            color: #d64545;
            border-radius: 8px;
            padding: 5px 10px;
            font-weight: 600;
        }
        QPushButton {
            background: #ffffff;
            border: 1px solid #d7dee8;
            border-radius: 7px;
            padding: 8px 14px;
            color: #243042;
        }
        QPushButton:hover {
            border-color: #13a389;
            color: #0f8f79;
        }
        QPushButton:pressed {
            background: #edf9f6;
        }
        QPushButton#PrimaryButton {
            background: #13a389;
            border-color: #13a389;
            color: white;
            font-weight: 600;
        }
        QPushButton#PrimaryButton:hover {
            background: #0f927b;
            color: white;
        }
        QPushButton#NavButton {
            text-align: left;
            border: none;
            background: transparent;
            padding: 10px 14px;
            color: #5f6f83;
            font-weight: 600;
        }
        QPushButton#NavButton:checked {
            background: #e8f7f2;
            color: #0f8f79;
            border-radius: 7px;
        }
        QPushButton#DeviceOn {
            background: #13a389;
            border-color: #13a389;
            color: white;
            font-weight: 600;
        }
        QPushButton#DangerButton {
            background: #ffffff;
            border-color: #f0b4b4;
            color: #d64545;
        }
        QLineEdit, QComboBox {
            background: #ffffff;
            border: 1px solid #d7dee8;
            border-radius: 7px;
            padding: 8px 10px;
            min-height: 20px;
        }
        QLineEdit:focus, QComboBox:focus {
            border-color: #13a389;
        }
        QTableWidget, QTableView {
            background: #ffffff;
            border: 1px solid #e4e8ef;
            border-radius: 8px;
            gridline-color: #edf0f5;
            selection-background-color: #e8f7f2;
            selection-color: #1d2b3a;
        }
        QHeaderView::section {
            background: #f0f4f8;
            color: #5f6f83;
            border: none;
            padding: 8px;
            font-weight: 600;
        }
        QChartView {
            background: #ffffff;
            border-radius: 8px;
        }
    )");
}
