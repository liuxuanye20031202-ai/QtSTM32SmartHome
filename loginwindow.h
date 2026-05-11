#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QDialog>

class DatabaseManager;
class QLabel;
class QLineEdit;

class LoginWindow : public QDialog
{
    Q_OBJECT

public:
    explicit LoginWindow(DatabaseManager *database, QWidget *parent = nullptr);

private slots:
    void attemptLogin();

private:
    DatabaseManager *m_database = nullptr;
    QLineEdit *m_usernameEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLabel *m_messageLabel = nullptr;
};

#endif // LOGINWINDOW_H
