#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "models.h"

#include <QMainWindow>
#include <QVector>

QT_BEGIN_NAMESPACE
class QComboBox;
class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;
QT_END_NAMESPACE

namespace QtCharts {
class QChartView;
class QLineSeries;
class QDateTimeAxis;
class QValueAxis;
}

class DatabaseManager;
class SerialManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager *database, QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void refreshPorts();
    void toggleSerialConnection();
    void handleConnectedChanged(bool connected);
    void handleSerialError(const QString &message);
    void handleSensorData(const SensorData &data);
    void refreshHistory();
    void clearHistory();
    void addSimulatedData();

private:
    QWidget *createCentralWidget();
    QWidget *createSidebar();
    QWidget *createTopBar();
    QWidget *createDashboardPage();
    QWidget *createChartPage();
    QWidget *createControlPage();
    QWidget *createHistoryPage();
    QFrame *createStatusCard(const QString &title, QLabel **valueLabel, QLabel **subLabel);
    QPushButton *createNavButton(const QString &text, int pageIndex);
    QPushButton *createDeviceButton(const QString &title);

    void switchPage(int index);
    void appendLog(const QString &message);
    void updateStatusCards(const SensorData &data);
    void updateDeviceState(const DeviceState &state);
    void updateDeviceButton(QPushButton *button, bool enabled);
    void updateChart(const SensorData &data);
    void updateAlarm(const SensorData &data);
    void sendDeviceToggle(const QString &deviceKey, const QString &deviceName, QPushButton *button);
    void sendMode(const QString &modeKey, const QString &modeName);

    DatabaseManager *m_database = nullptr;
    SerialManager *m_serial = nullptr;

    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QPushButton *m_connectButton = nullptr;
    QLabel *m_serialStatusLabel = nullptr;
    QLabel *m_databasePathLabel = nullptr;

    QStackedWidget *m_stack = nullptr;
    QVector<QPushButton *> m_navButtons;

    QLabel *m_temperatureValue = nullptr;
    QLabel *m_temperatureSub = nullptr;
    QLabel *m_humidityValue = nullptr;
    QLabel *m_humiditySub = nullptr;
    QLabel *m_lightValue = nullptr;
    QLabel *m_lightSub = nullptr;
    QLabel *m_personValue = nullptr;
    QLabel *m_personSub = nullptr;
    QLabel *m_doorValue = nullptr;
    QLabel *m_doorSub = nullptr;
    QLabel *m_alarmLabel = nullptr;
    QLabel *m_lastUpdateLabel = nullptr;

    QPushButton *m_fanButton = nullptr;
    QPushButton *m_bedroomButton = nullptr;
    QPushButton *m_livingButton = nullptr;
    QPushButton *m_relayButton = nullptr;

    QTableWidget *m_historyTable = nullptr;
    QPlainTextEdit *m_logEdit = nullptr;

    QtCharts::QLineSeries *m_temperatureSeries = nullptr;
    QtCharts::QLineSeries *m_humiditySeries = nullptr;
    QtCharts::QDateTimeAxis *m_timeAxis = nullptr;
    QtCharts::QValueAxis *m_valueAxis = nullptr;

    QVector<SensorData> m_recentPoints;
    DeviceState m_deviceState;
    bool m_alarmActive = false;
};

#endif // MAINWINDOW_H
