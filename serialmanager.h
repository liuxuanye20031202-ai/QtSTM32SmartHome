#ifndef SERIALMANAGER_H
#define SERIALMANAGER_H

#include "models.h"

#include <QObject>
#include <QSerialPort>
#include <QStringList>

class SerialManager : public QObject
{
    Q_OBJECT

public:
    explicit SerialManager(QObject *parent = nullptr);

    QStringList availablePorts() const;
    bool connectToPort(const QString &portName, qint32 baudRate);
    void disconnectPort();
    bool isConnected() const;
    QString portName() const;

public slots:
    void sendRawCommand(const QString &command);
    void sendDeviceCommand(const QString &deviceKey, bool enabled);
    void sendModeCommand(const QString &modeKey);

signals:
    void connectedChanged(bool connected);
    void sensorDataReceived(const SensorData &data);
    void rawLineReceived(const QString &line);
    void commandSent(const QString &command);
    void errorOccurred(const QString &message);

private slots:
    void handleReadyRead();
    void handleError(QSerialPort::SerialPortError error);

private:
    void consumeBuffer();

    QSerialPort m_port;
    QByteArray m_buffer;
};

#endif // SERIALMANAGER_H
