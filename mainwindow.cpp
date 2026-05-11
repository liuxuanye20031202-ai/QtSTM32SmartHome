#include "mainwindow.h"

#include "databasemanager.h"
#include "serialmanager.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLegend>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include <QAbstractItemView>
#include <QComboBox>
#include <QDateTime>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QStackedWidget>
#include <QStyle>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTime>
#include <QVBoxLayout>

namespace {

QString yesNo(bool value, const QString &yesText, const QString &noText)
{
    return value ? yesText : noText;
}

QString timeText(const QDateTime &time)
{
    return time.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

} // namespace

MainWindow::MainWindow(DatabaseManager *database, QWidget *parent)
    : QMainWindow(parent),
      m_database(database),
      m_serial(new SerialManager(this))
{
    setObjectName(QStringLiteral("MainWindow"));
    setWindowTitle(QStringLiteral("Qt5 STM32 智能家居监控系统"));
    resize(1280, 780);
    setMinimumSize(1080, 680);

    setCentralWidget(createCentralWidget());

    connect(m_serial, &SerialManager::connectedChanged, this, &MainWindow::handleConnectedChanged);
    connect(m_serial, &SerialManager::sensorDataReceived, this, &MainWindow::handleSensorData);
    connect(m_serial, &SerialManager::errorOccurred, this, &MainWindow::handleSerialError);
    connect(m_serial, &SerialManager::rawLineReceived, this, [this](const QString &line) {
        appendLog(QStringLiteral("RX  %1").arg(line));
    });
    connect(m_serial, &SerialManager::commandSent, this, [this](const QString &command) {
        appendLog(QStringLiteral("TX  %1").arg(command));
    });

    refreshPorts();
    refreshHistory();
}

MainWindow::~MainWindow() = default;

void MainWindow::refreshPorts()
{
    const QString current = m_portCombo ? m_portCombo->currentText() : QString();
    m_portCombo->clear();
    m_portCombo->addItems(m_serial->availablePorts());

    const int previousIndex = m_portCombo->findText(current);
    if (previousIndex >= 0) {
        m_portCombo->setCurrentIndex(previousIndex);
    }

    if (m_portCombo->count() == 0) {
        m_portCombo->addItem(QStringLiteral("未发现串口"));
    }
}

void MainWindow::toggleSerialConnection()
{
    if (m_serial->isConnected()) {
        m_serial->disconnectPort();
        return;
    }

    const QString port = m_portCombo->currentText();
    if (port == QStringLiteral("未发现串口")) {
        QMessageBox::information(this, QStringLiteral("串口提示"), QStringLiteral("当前未发现可用串口，请连接设备后刷新。"));
        return;
    }

    const qint32 baudRate = m_baudCombo->currentText().toInt();
    if (!m_serial->connectToPort(port, baudRate)) {
        QMessageBox::warning(this, QStringLiteral("连接失败"), QStringLiteral("无法打开串口：%1").arg(port));
    }
}

void MainWindow::handleConnectedChanged(bool connected)
{
    m_connectButton->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    m_connectButton->setObjectName(connected ? QStringLiteral("DangerButton") : QStringLiteral("PrimaryButton"));
    m_connectButton->style()->unpolish(m_connectButton);
    m_connectButton->style()->polish(m_connectButton);

    m_serialStatusLabel->setObjectName(connected ? QStringLiteral("GoodBadge") : QStringLiteral("WarnBadge"));
    m_serialStatusLabel->setText(connected
                                 ? QStringLiteral("已连接 %1").arg(m_serial->portName())
                                 : QStringLiteral("未连接"));
    m_serialStatusLabel->style()->unpolish(m_serialStatusLabel);
    m_serialStatusLabel->style()->polish(m_serialStatusLabel);
}

void MainWindow::handleSerialError(const QString &message)
{
    appendLog(QStringLiteral("ERR %1").arg(message));
}

void MainWindow::handleSensorData(const SensorData &data)
{
    updateStatusCards(data);
    updateDeviceState(data.devices);
    updateChart(data);
    updateAlarm(data);

    if (m_database) {
        m_database->insertSensorLog(data);
    }
}

void MainWindow::refreshHistory()
{
    if (!m_historyTable || !m_database) {
        return;
    }

    const QVector<SensorData> rows = m_database->recentSensorLogs(24, 500);
    m_historyTable->setRowCount(rows.size());

    for (int row = 0; row < rows.size(); ++row) {
        const SensorData &data = rows.at(row);
        const QStringList values = {
            timeText(data.timestamp),
            QString::number(data.temperature, 'f', 1),
            QString::number(data.humidity, 'f', 1),
            QString::number(data.light),
            yesNo(data.personDetected, QStringLiteral("有人"), QStringLiteral("无人")),
            yesNo(data.doorOpen, QStringLiteral("打开"), QStringLiteral("关闭")),
            yesNo(data.devices.fan, QStringLiteral("开"), QStringLiteral("关")),
            yesNo(data.devices.bedroomLight, QStringLiteral("开"), QStringLiteral("关")),
            yesNo(data.devices.livingLight, QStringLiteral("开"), QStringLiteral("关")),
            yesNo(data.devices.relay, QStringLiteral("开"), QStringLiteral("关"))
        };

        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values.at(column));
            item->setTextAlignment(Qt::AlignCenter);
            m_historyTable->setItem(row, column, item);
        }
    }
}

void MainWindow::clearHistory()
{
    if (!m_database) {
        return;
    }

    const int result = QMessageBox::question(this,
                                             QStringLiteral("清空数据"),
                                             QStringLiteral("确认清空传感器历史记录和设备事件吗？"));
    if (result != QMessageBox::Yes) {
        return;
    }

    if (!m_database->clearDemoData()) {
        QMessageBox::warning(this, QStringLiteral("数据库错误"), m_database->lastError());
        return;
    }

    m_recentPoints.clear();
    m_temperatureSeries->clear();
    m_humiditySeries->clear();
    refreshHistory();
}

void MainWindow::addSimulatedData()
{
    SensorData data;
    data.temperature = 21.5 + QRandomGenerator::global()->generateDouble() * 11.0;
    data.humidity = 35.0 + QRandomGenerator::global()->generateDouble() * 50.0;
    data.light = QRandomGenerator::global()->bounded(120, 900);
    data.personDetected = QRandomGenerator::global()->bounded(0, 2) == 1;
    data.doorOpen = QRandomGenerator::global()->bounded(0, 2) == 1;
    data.devices = m_deviceState;
    data.rawLine = QStringLiteral("SIM");
    handleSensorData(data);
    appendLog(QStringLiteral("SIM T=%1;H=%2;L=%3")
                  .arg(data.temperature, 0, 'f', 1)
                  .arg(data.humidity, 0, 'f', 1)
                  .arg(data.light));
}

QWidget *MainWindow::createCentralWidget()
{
    auto *root = new QWidget(this);
    auto *layout = new QHBoxLayout(root);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(16);

    layout->addWidget(createSidebar(), 0);

    auto *right = new QWidget(root);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(14);

    rightLayout->addWidget(createTopBar());

    m_stack = new QStackedWidget(right);
    m_stack->addWidget(createDashboardPage());
    m_stack->addWidget(createChartPage());
    m_stack->addWidget(createControlPage());
    m_stack->addWidget(createHistoryPage());

    rightLayout->addWidget(m_stack, 1);
    layout->addWidget(right, 1);

    switchPage(0);
    return root;
}

QWidget *MainWindow::createSidebar()
{
    auto *sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("Sidebar"));
    sidebar->setFixedWidth(220);

    auto *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(16, 20, 16, 20);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("Smart Home"), sidebar);
    title->setObjectName(QStringLiteral("Title"));
    auto *subtitle = new QLabel(QStringLiteral("Qt5 上位机"), sidebar);
    subtitle->setObjectName(QStringLiteral("Muted"));

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(18);
    layout->addWidget(createNavButton(QStringLiteral("监控首页"), 0));
    layout->addWidget(createNavButton(QStringLiteral("温湿度曲线"), 1));
    layout->addWidget(createNavButton(QStringLiteral("设备控制"), 2));
    layout->addWidget(createNavButton(QStringLiteral("历史记录"), 3));
    layout->addStretch();

    m_databasePathLabel = new QLabel(m_database ? m_database->databasePath() : QString(), sidebar);
    m_databasePathLabel->setObjectName(QStringLiteral("Muted"));
    m_databasePathLabel->setWordWrap(true);
    layout->addWidget(new QLabel(QStringLiteral("SQLite 数据库"), sidebar));
    layout->addWidget(m_databasePathLabel);

    return sidebar;
}

QWidget *MainWindow::createTopBar()
{
    auto *topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("TopBar"));
    auto *layout = new QHBoxLayout(topBar);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(10);

    m_portCombo = new QComboBox(topBar);
    m_baudCombo = new QComboBox(topBar);
    m_baudCombo->addItems({QStringLiteral("9600"), QStringLiteral("115200"), QStringLiteral("57600")});
    m_baudCombo->setCurrentText(QStringLiteral("115200"));

    auto *refreshButton = new QPushButton(QStringLiteral("刷新串口"), topBar);
    m_connectButton = new QPushButton(QStringLiteral("连接"), topBar);
    m_connectButton->setObjectName(QStringLiteral("PrimaryButton"));

    m_serialStatusLabel = new QLabel(QStringLiteral("未连接"), topBar);
    m_serialStatusLabel->setObjectName(QStringLiteral("WarnBadge"));

    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::toggleSerialConnection);

    layout->addWidget(new QLabel(QStringLiteral("串口"), topBar));
    layout->addWidget(m_portCombo);
    layout->addWidget(new QLabel(QStringLiteral("波特率"), topBar));
    layout->addWidget(m_baudCombo);
    layout->addWidget(refreshButton);
    layout->addWidget(m_connectButton);
    layout->addStretch();
    layout->addWidget(m_serialStatusLabel);

    return topBar;
}

QWidget *MainWindow::createDashboardPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *headerLayout = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("环境实时监控"), page);
    title->setObjectName(QStringLiteral("PageTitle"));
    m_alarmLabel = new QLabel(QStringLiteral("状态正常"), page);
    m_alarmLabel->setObjectName(QStringLiteral("GoodBadge"));
    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(m_alarmLabel);
    layout->addLayout(headerLayout);

    auto *grid = new QGridLayout();
    grid->setSpacing(14);
    grid->addWidget(createStatusCard(QStringLiteral("温度"), &m_temperatureValue, &m_temperatureSub), 0, 0);
    grid->addWidget(createStatusCard(QStringLiteral("湿度"), &m_humidityValue, &m_humiditySub), 0, 1);
    grid->addWidget(createStatusCard(QStringLiteral("光照强度"), &m_lightValue, &m_lightSub), 0, 2);
    grid->addWidget(createStatusCard(QStringLiteral("人体感应"), &m_personValue, &m_personSub), 1, 0);
    grid->addWidget(createStatusCard(QStringLiteral("门窗状态"), &m_doorValue, &m_doorSub), 1, 1);

    m_lastUpdateLabel = new QLabel(QStringLiteral("等待 STM32 数据..."), page);
    m_lastUpdateLabel->setObjectName(QStringLiteral("Muted"));
    auto *infoCard = new QFrame(page);
    infoCard->setObjectName(QStringLiteral("Card"));
    auto *infoLayout = new QVBoxLayout(infoCard);
    infoLayout->setContentsMargins(18, 18, 18, 18);
    auto *infoTitle = new QLabel(QStringLiteral("运行信息"), infoCard);
    infoTitle->setObjectName(QStringLiteral("CardTitle"));
    infoLayout->addWidget(infoTitle);
    infoLayout->addWidget(m_lastUpdateLabel);
    infoLayout->addStretch();
    grid->addWidget(infoCard, 1, 2);

    layout->addLayout(grid, 1);

    m_logEdit = new QPlainTextEdit(page);
    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumBlockCount(200);
    m_logEdit->setPlaceholderText(QStringLiteral("串口通信日志"));
    layout->addWidget(m_logEdit, 1);

    return page;
}

QWidget *MainWindow::createChartPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *header = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("温湿度动态曲线"), page);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto *simulateButton = new QPushButton(QStringLiteral("模拟一条数据"), page);
    simulateButton->setObjectName(QStringLiteral("PrimaryButton"));
    connect(simulateButton, &QPushButton::clicked, this, &MainWindow::addSimulatedData);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(simulateButton);
    layout->addLayout(header);

    m_temperatureSeries = new QtCharts::QLineSeries(page);
    m_temperatureSeries->setName(QStringLiteral("温度 °C"));
    m_humiditySeries = new QtCharts::QLineSeries(page);
    m_humiditySeries->setName(QStringLiteral("湿度 %"));

    auto *chart = new QtCharts::QChart();
    chart->addSeries(m_temperatureSeries);
    chart->addSeries(m_humiditySeries);
    chart->setTitle(QStringLiteral("最近 100 个实时采样点"));
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    m_timeAxis = new QtCharts::QDateTimeAxis();
    m_timeAxis->setFormat(QStringLiteral("HH:mm:ss"));
    m_timeAxis->setTitleText(QStringLiteral("时间"));
    m_valueAxis = new QtCharts::QValueAxis();
    m_valueAxis->setRange(0, 100);
    m_valueAxis->setTitleText(QStringLiteral("数值"));

    chart->addAxis(m_timeAxis, Qt::AlignBottom);
    chart->addAxis(m_valueAxis, Qt::AlignLeft);
    m_temperatureSeries->attachAxis(m_timeAxis);
    m_temperatureSeries->attachAxis(m_valueAxis);
    m_humiditySeries->attachAxis(m_timeAxis);
    m_humiditySeries->attachAxis(m_valueAxis);

    auto *chartView = new QtCharts::QChartView(chart, page);
    chartView->setRenderHint(QPainter::Antialiasing);
    layout->addWidget(chartView, 1);

    return page;
}

QWidget *MainWindow::createControlPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("设备远程控制"), page);
    title->setObjectName(QStringLiteral("PageTitle"));
    layout->addWidget(title);

    auto *grid = new QGridLayout();
    grid->setSpacing(14);

    m_fanButton = createDeviceButton(QStringLiteral("风扇 / 空调模拟"));
    m_bedroomButton = createDeviceButton(QStringLiteral("卧室灯"));
    m_livingButton = createDeviceButton(QStringLiteral("客厅灯"));
    m_relayButton = createDeviceButton(QStringLiteral("继电器"));

    connect(m_fanButton, &QPushButton::clicked, this, [this]() { sendDeviceToggle(QStringLiteral("FAN"), QStringLiteral("风扇"), m_fanButton); });
    connect(m_bedroomButton, &QPushButton::clicked, this, [this]() { sendDeviceToggle(QStringLiteral("BED"), QStringLiteral("卧室灯"), m_bedroomButton); });
    connect(m_livingButton, &QPushButton::clicked, this, [this]() { sendDeviceToggle(QStringLiteral("LIV"), QStringLiteral("客厅灯"), m_livingButton); });
    connect(m_relayButton, &QPushButton::clicked, this, [this]() { sendDeviceToggle(QStringLiteral("REL"), QStringLiteral("继电器"), m_relayButton); });

    grid->addWidget(m_fanButton, 0, 0);
    grid->addWidget(m_bedroomButton, 0, 1);
    grid->addWidget(m_livingButton, 1, 0);
    grid->addWidget(m_relayButton, 1, 1);
    layout->addLayout(grid);

    auto *modeCard = new QFrame(page);
    modeCard->setObjectName(QStringLiteral("Card"));
    auto *modeLayout = new QVBoxLayout(modeCard);
    modeLayout->setContentsMargins(18, 18, 18, 18);
    modeLayout->setSpacing(12);

    auto *modeTitle = new QLabel(QStringLiteral("情景模式"), modeCard);
    modeTitle->setObjectName(QStringLiteral("CardTitle"));
    auto *modeButtons = new QHBoxLayout();
    const QList<QPair<QString, QString>> modes = {
        {QStringLiteral("HOME"), QStringLiteral("回家模式")},
        {QStringLiteral("AWAY"), QStringLiteral("离家模式")},
        {QStringLiteral("SLEEP"), QStringLiteral("睡眠模式")}
    };
    for (const auto &mode : modes) {
        auto *button = new QPushButton(mode.second, modeCard);
        connect(button, &QPushButton::clicked, this, [this, mode]() { sendMode(mode.first, mode.second); });
        modeButtons->addWidget(button);
    }
    modeLayout->addWidget(modeTitle);
    modeLayout->addLayout(modeButtons);
    layout->addWidget(modeCard);
    layout->addStretch();

    updateDeviceState(m_deviceState);
    return page;
}

QWidget *MainWindow::createHistoryPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *header = new QHBoxLayout();
    auto *title = new QLabel(QStringLiteral("近 24 小时历史记录"), page);
    title->setObjectName(QStringLiteral("PageTitle"));
    auto *refreshButton = new QPushButton(QStringLiteral("刷新"), page);
    refreshButton->setObjectName(QStringLiteral("PrimaryButton"));
    auto *clearButton = new QPushButton(QStringLiteral("清空演示数据"), page);
    clearButton->setObjectName(QStringLiteral("DangerButton"));
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshHistory);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearHistory);

    header->addWidget(title);
    header->addStretch();
    header->addWidget(refreshButton);
    header->addWidget(clearButton);
    layout->addLayout(header);

    m_historyTable = new QTableWidget(page);
    m_historyTable->setColumnCount(10);
    m_historyTable->setHorizontalHeaderLabels({
        QStringLiteral("时间"),
        QStringLiteral("温度"),
        QStringLiteral("湿度"),
        QStringLiteral("光照"),
        QStringLiteral("人体"),
        QStringLiteral("门窗"),
        QStringLiteral("风扇"),
        QStringLiteral("卧室灯"),
        QStringLiteral("客厅灯"),
        QStringLiteral("继电器")
    });
    m_historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_historyTable, 1);

    return page;
}

QFrame *MainWindow::createStatusCard(const QString &title, QLabel **valueLabel, QLabel **subLabel)
{
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("Card"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(10);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("CardTitle"));
    *valueLabel = new QLabel(QStringLiteral("--"), card);
    (*valueLabel)->setObjectName(QStringLiteral("CardValue"));
    *subLabel = new QLabel(QStringLiteral("等待数据"), card);
    (*subLabel)->setObjectName(QStringLiteral("Muted"));

    layout->addWidget(titleLabel);
    layout->addWidget(*valueLabel);
    layout->addWidget(*subLabel);
    layout->addStretch();

    return card;
}

QPushButton *MainWindow::createNavButton(const QString &text, int pageIndex)
{
    auto *button = new QPushButton(text, this);
    button->setObjectName(QStringLiteral("NavButton"));
    button->setCheckable(true);
    connect(button, &QPushButton::clicked, this, [this, pageIndex]() { switchPage(pageIndex); });
    m_navButtons.append(button);
    return button;
}

QPushButton *MainWindow::createDeviceButton(const QString &title)
{
    auto *button = new QPushButton(title + QStringLiteral("\n当前：关闭"), this);
    button->setMinimumHeight(96);
    button->setCheckable(true);
    return button;
}

void MainWindow::switchPage(int index)
{
    if (!m_stack || index < 0 || index >= m_stack->count()) {
        return;
    }
    m_stack->setCurrentIndex(index);
    for (int i = 0; i < m_navButtons.size(); ++i) {
        m_navButtons.at(i)->setChecked(i == index);
    }
    if (index == 3) {
        refreshHistory();
    }
}

void MainWindow::appendLog(const QString &message)
{
    if (!m_logEdit) {
        return;
    }
    m_logEdit->appendPlainText(QStringLiteral("[%1] %2")
                                   .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")))
                                   .arg(message));
}

void MainWindow::updateStatusCards(const SensorData &data)
{
    m_temperatureValue->setText(QStringLiteral("%1 °C").arg(data.temperature, 0, 'f', 1));
    m_temperatureSub->setText(data.temperature > 30.0 ? QStringLiteral("温度偏高") : QStringLiteral("温度正常"));
    m_humidityValue->setText(QStringLiteral("%1 %").arg(data.humidity, 0, 'f', 1));
    m_humiditySub->setText((data.humidity > 80.0 || data.humidity < 30.0) ? QStringLiteral("湿度异常") : QStringLiteral("湿度正常"));
    m_lightValue->setText(QString::number(data.light));
    m_lightSub->setText(QStringLiteral("光敏电阻采样值"));
    m_personValue->setText(yesNo(data.personDetected, QStringLiteral("有人"), QStringLiteral("无人")));
    m_personSub->setText(QStringLiteral("人体红外传感器"));
    m_doorValue->setText(yesNo(data.doorOpen, QStringLiteral("打开"), QStringLiteral("关闭")));
    m_doorSub->setText(QStringLiteral("门磁状态"));
    m_lastUpdateLabel->setText(QStringLiteral("最近更新时间：%1\n原始帧：%2")
                                   .arg(timeText(data.timestamp), data.rawLine.isEmpty() ? QStringLiteral("本地模拟") : data.rawLine));
}

void MainWindow::updateDeviceState(const DeviceState &state)
{
    m_deviceState = state;
    updateDeviceButton(m_fanButton, state.fan);
    updateDeviceButton(m_bedroomButton, state.bedroomLight);
    updateDeviceButton(m_livingButton, state.livingLight);
    updateDeviceButton(m_relayButton, state.relay);
}

void MainWindow::updateDeviceButton(QPushButton *button, bool enabled)
{
    if (!button) {
        return;
    }
    const QString baseText = button->text().section('\n', 0, 0);
    button->setChecked(enabled);
    button->setText(QStringLiteral("%1\n当前：%2").arg(baseText, enabled ? QStringLiteral("开启") : QStringLiteral("关闭")));
    button->setObjectName(enabled ? QStringLiteral("DeviceOn") : QString());
    button->style()->unpolish(button);
    button->style()->polish(button);
}

void MainWindow::updateChart(const SensorData &data)
{
    m_recentPoints.append(data);
    while (m_recentPoints.size() > 100) {
        m_recentPoints.removeFirst();
    }

    m_temperatureSeries->clear();
    m_humiditySeries->clear();

    double minValue = 100.0;
    double maxValue = 0.0;
    for (const SensorData &point : qAsConst(m_recentPoints)) {
        const qint64 x = point.timestamp.toMSecsSinceEpoch();
        m_temperatureSeries->append(x, point.temperature);
        m_humiditySeries->append(x, point.humidity);
        minValue = qMin(minValue, qMin(point.temperature, point.humidity));
        maxValue = qMax(maxValue, qMax(point.temperature, point.humidity));
    }

    const QDateTime start = m_recentPoints.first().timestamp.addSecs(-10);
    const QDateTime end = m_recentPoints.last().timestamp.addSecs(10);
    m_timeAxis->setRange(start, end);
    m_valueAxis->setRange(qMax(0.0, minValue - 5.0), qMax(40.0, maxValue + 5.0));
}

void MainWindow::updateAlarm(const SensorData &data)
{
    const bool temperatureAlarm = data.temperature > 30.0;
    const bool humidityAlarm = data.humidity > 80.0 || data.humidity < 30.0;
    const bool alarm = temperatureAlarm || humidityAlarm;

    m_alarmLabel->setObjectName(alarm ? QStringLiteral("WarnBadge") : QStringLiteral("GoodBadge"));
    m_alarmLabel->setText(alarm ? QStringLiteral("环境报警") : QStringLiteral("状态正常"));
    m_alarmLabel->style()->unpolish(m_alarmLabel);
    m_alarmLabel->style()->polish(m_alarmLabel);

    if (alarm && !m_alarmActive) {
        QStringList reasons;
        if (temperatureAlarm) {
            reasons << QStringLiteral("温度高于 30°C");
        }
        if (humidityAlarm) {
            reasons << QStringLiteral("湿度超出 30% - 80% 范围");
        }
        QMessageBox::warning(this, QStringLiteral("环境报警"), reasons.join(QStringLiteral("\n")));
    }
    m_alarmActive = alarm;
}

void MainWindow::sendDeviceToggle(const QString &deviceKey, const QString &deviceName, QPushButton *button)
{
    const bool targetState = button->isChecked();
    m_serial->sendDeviceCommand(deviceKey, targetState);
    if (m_database) {
        m_database->insertDeviceEvent(deviceName, targetState, QStringLiteral("manual"));
    }

    if (deviceKey == QStringLiteral("FAN")) {
        m_deviceState.fan = targetState;
    } else if (deviceKey == QStringLiteral("BED")) {
        m_deviceState.bedroomLight = targetState;
    } else if (deviceKey == QStringLiteral("LIV")) {
        m_deviceState.livingLight = targetState;
    } else if (deviceKey == QStringLiteral("REL")) {
        m_deviceState.relay = targetState;
    }
    updateDeviceState(m_deviceState);
}

void MainWindow::sendMode(const QString &modeKey, const QString &modeName)
{
    m_serial->sendModeCommand(modeKey);
    if (m_database) {
        m_database->insertDeviceEvent(QStringLiteral("MODE:%1").arg(modeName), true, QStringLiteral("scene"));
    }
}
