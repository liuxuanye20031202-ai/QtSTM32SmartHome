#include "loginwindow.h"

#include "databasemanager.h"

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

LoginWindow::LoginWindow(DatabaseManager *database, QWidget *parent)
    : QDialog(parent),
      m_database(database)
{
    setObjectName(QStringLiteral("LoginWindow"));
    setWindowTitle(QStringLiteral("智能家居系统 - 登录"));
    setFixedSize(860, 520);

    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(42, 42, 42, 42);
    rootLayout->setSpacing(28);

    auto *introPanel = new QFrame(this);
    introPanel->setObjectName(QStringLiteral("LoginCard"));
    auto *introLayout = new QVBoxLayout(introPanel);
    introLayout->setContentsMargins(30, 34, 30, 34);
    introLayout->setSpacing(18);

    auto *systemTitle = new QLabel(QStringLiteral("Qt + STM32\n智能家居上位机"), introPanel);
    systemTitle->setObjectName(QStringLiteral("Title"));
    auto *introText = new QLabel(QStringLiteral("串口实时采集环境数据，SQLite 保存历史记录，动态图表展示温湿度变化。"), introPanel);
    introText->setObjectName(QStringLiteral("Muted"));
    introText->setWordWrap(true);

    auto *feature1 = new QLabel(QStringLiteral("实时监控  /  设备控制  /  阈值报警"), introPanel);
    feature1->setObjectName(QStringLiteral("GoodBadge"));
    auto *feature2 = new QLabel(QStringLiteral("默认账号：admin    密码：123456"), introPanel);
    feature2->setObjectName(QStringLiteral("Muted"));

    introLayout->addWidget(systemTitle);
    introLayout->addWidget(introText);
    introLayout->addStretch();
    introLayout->addWidget(feature1);
    introLayout->addWidget(feature2);

    auto *loginPanel = new QFrame(this);
    loginPanel->setObjectName(QStringLiteral("LoginCard"));
    auto *loginLayout = new QVBoxLayout(loginPanel);
    loginLayout->setContentsMargins(34, 34, 34, 34);
    loginLayout->setSpacing(16);

    auto *loginTitle = new QLabel(QStringLiteral("用户登录"), loginPanel);
    loginTitle->setObjectName(QStringLiteral("Title"));
    auto *loginSubTitle = new QLabel(QStringLiteral("请输入本地账号进入监控系统"), loginPanel);
    loginSubTitle->setObjectName(QStringLiteral("Muted"));

    m_usernameEdit = new QLineEdit(loginPanel);
    m_usernameEdit->setPlaceholderText(QStringLiteral("用户名"));
    m_usernameEdit->setText(QStringLiteral("admin"));

    m_passwordEdit = new QLineEdit(loginPanel);
    m_passwordEdit->setPlaceholderText(QStringLiteral("密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setText(QStringLiteral("123456"));

    m_messageLabel = new QLabel(loginPanel);
    m_messageLabel->setObjectName(QStringLiteral("Muted"));
    m_messageLabel->setMinimumHeight(24);

    auto *loginButton = new QPushButton(QStringLiteral("登录系统"), loginPanel);
    loginButton->setObjectName(QStringLiteral("PrimaryButton"));
    loginButton->setMinimumHeight(42);
    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::attemptLogin);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginWindow::attemptLogin);

    loginLayout->addWidget(loginTitle);
    loginLayout->addWidget(loginSubTitle);
    loginLayout->addSpacing(16);
    loginLayout->addWidget(m_usernameEdit);
    loginLayout->addWidget(m_passwordEdit);
    loginLayout->addWidget(m_messageLabel);
    loginLayout->addWidget(loginButton);
    loginLayout->addStretch();

    rootLayout->addWidget(introPanel, 5);
    rootLayout->addWidget(loginPanel, 4);
}

void LoginWindow::attemptLogin()
{
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_messageLabel->setObjectName(QStringLiteral("WarnBadge"));
        m_messageLabel->setText(QStringLiteral("用户名和密码不能为空"));
        m_messageLabel->style()->unpolish(m_messageLabel);
        m_messageLabel->style()->polish(m_messageLabel);
        return;
    }

    if (!m_database || !m_database->validateUser(username, password)) {
        m_messageLabel->setObjectName(QStringLiteral("WarnBadge"));
        m_messageLabel->setText(QStringLiteral("账号或密码错误"));
        m_messageLabel->style()->unpolish(m_messageLabel);
        m_messageLabel->style()->polish(m_messageLabel);
        return;
    }

    accept();
}
