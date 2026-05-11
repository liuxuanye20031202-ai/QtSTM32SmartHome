#include "databasemanager.h"
#include "loginwindow.h"
#include "mainwindow.h"
#include "stylehelper.h"

#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    StyleHelper::apply(app);

    DatabaseManager database;
    if (!database.initialize()) {
        QMessageBox::critical(nullptr,
                              QStringLiteral("数据库初始化失败"),
                              QStringLiteral("无法创建或打开 SQLite 数据库：\n%1").arg(database.lastError()));
        return 1;
    }

    LoginWindow login(&database);
    if (login.exec() != QDialog::Accepted) {
        return 0;
    }

    MainWindow window(&database);
    window.show();

    return app.exec();
}
