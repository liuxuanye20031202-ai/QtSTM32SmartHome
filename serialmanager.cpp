#include "serialmanager.h"

#include "serialprotocol.h"

#include <QSerialPortInfo>
#include <QTextCodec>

SerialManager::SerialManager(QObject *parent)
    : QObject(parent)
{
    connect(&m_port, &QSerialPort::readyRead, this, &SerialManager::handleReadyRead);
    connect(&m_port, QOverload<QSerialPort::SerialPortError>::of(&QSerialPort::errorOccurred),
            this, &SerialManager::handleError);
}

QStringList SerialManager::availablePorts() const
{
    QStringList ports;
    const QList<QSerialPortInfo> infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : infos) {
        ports << info.portName();
    }
    return ports;
}

bool SerialManager::connectToPort(const QString &portName, qint32 baudRate)
{
    if (m_port.isOpen()) {
        m_port.close();
    }

    m_port.setPortName(portName);
    m_port.setBaudRate(baudRate);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_port.open(QIODevice::ReadWrite)) {
        emit errorOccurred(m_port.errorString());
        emit connectedChanged(false);
        return false;
    }

    emit connectedChanged(true);
    return true;
}

void SerialManager::disconnectPort()
{
    if (m_port.isOpen()) {
        m_port.close();
    }
    emit connectedChanged(false);
}

bool SerialManager::isConnected() const
{
    return m_port.isOpen();
}

QString SerialManager::portName() const
{
    return m_port.portName();
}

void SerialManager::sendRawCommand(const QString &command)
{
    if (!m_port.isOpen()) {
        emit errorOccurred(QStringLiteral("串口未连接，无法发送指令"));
        return;
    }

    m_port.write(command.toUtf8());
    emit commandSent(command.trimmed());
}

void SerialManager::sendDeviceCommand(const QString &deviceKey, bool enabled)
{
    sendRawCommand(SerialProtocol::deviceCommand(deviceKey, enabled));
}

void SerialManager::sendModeCommand(const QString &modeKey)
{
    sendRawCommand(SerialProtocol::modeCommand(modeKey));
}

void SerialManager::handleReadyRead()
{
    m_buffer.append(m_port.readAll());
    consumeBuffer();
}

void SerialManager::handleError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return;
    }

    emit errorOccurred(m_port.errorString());
    if (error == QSerialPort::ResourceError) {
        disconnectPort();
    }
}

void SerialManager::consumeBuffer()
{
    while (true) {
        int newline = m_buffer.indexOf('\n');
        int carriage = m_buffer.indexOf('\r');
        int end = -1;

        if (newline >= 0 && carriage >= 0) {
            end = qMin(newline, carriage);
        } else if (newline >= 0) {
            end = newline;
        } else if (carriage >= 0) {
            end = carriage;
        }

        if (end < 0) {
            break;
        }

        const QByteArray frame = m_buffer.left(end);
        int removeLength = end + 1;
        while (removeLength < m_buffer.size()
               && (m_buffer.at(removeLength) == '\n' || m_buffer.at(removeLength) == '\r')) {
            ++removeLength;
        }
        m_buffer.remove(0, removeLength);

        const QString line = QString::fromUtf8(frame).trimmed();
        if (line.isEmpty()) {
            continue;
        }

        emit rawLineReceived(line);

        SensorData data;
        QString errorMessage;
        if (SerialProtocol::parseSensorFrame(line, &data, &errorMessage)) {
            emit sensorDataReceived(data);
        } else {
            emit errorOccurred(QStringLiteral("串口帧解析失败：%1").arg(errorMessage));
        }
    }
}
