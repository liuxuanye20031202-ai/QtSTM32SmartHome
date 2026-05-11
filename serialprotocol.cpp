#include "serialprotocol.h"

#include <QMap>
#include <QStringList>

bool SerialProtocol::parseSensorFrame(const QString &line, SensorData *data, QString *errorMessage)
{
    if (!data) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("SensorData pointer is null");
        }
        return false;
    }

    const QString trimmed = line.trimmed();
    if (trimmed.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Empty frame");
        }
        return false;
    }

    QMap<QString, QString> fields;
    const QStringList pairs = trimmed.split(';', QString::SkipEmptyParts);
    for (const QString &pair : pairs) {
        const int index = pair.indexOf('=');
        if (index <= 0 || index == pair.size() - 1) {
            continue;
        }
        const QString key = pair.left(index).trimmed().toUpper();
        const QString value = pair.mid(index + 1).trimmed();
        fields.insert(key, value);
    }

    if (!fields.contains(QStringLiteral("T")) || !fields.contains(QStringLiteral("H"))) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Frame must contain T and H fields");
        }
        return false;
    }

    bool okTemperature = false;
    bool okHumidity = false;
    SensorData parsed;
    parsed.timestamp = QDateTime::currentDateTime();
    parsed.rawLine = trimmed;
    parsed.temperature = fields.value(QStringLiteral("T")).toDouble(&okTemperature);
    parsed.humidity = fields.value(QStringLiteral("H")).toDouble(&okHumidity);
    parsed.light = fields.value(QStringLiteral("L"), QStringLiteral("0")).toInt();
    parsed.personDetected = fields.value(QStringLiteral("P"), QStringLiteral("0")).toInt() != 0;
    parsed.doorOpen = fields.value(QStringLiteral("D"), QStringLiteral("0")).toInt() != 0;
    parsed.devices.fan = fields.value(QStringLiteral("FAN"), QStringLiteral("0")).toInt() != 0;
    parsed.devices.bedroomLight = fields.value(QStringLiteral("BED"), QStringLiteral("0")).toInt() != 0;
    parsed.devices.livingLight = fields.value(QStringLiteral("LIV"), QStringLiteral("0")).toInt() != 0;
    parsed.devices.relay = fields.value(QStringLiteral("REL"), QStringLiteral("0")).toInt() != 0;

    if (!okTemperature || !okHumidity) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Temperature or humidity is invalid");
        }
        return false;
    }

    *data = parsed;
    return true;
}

QString SerialProtocol::deviceCommand(const QString &deviceKey, bool enabled)
{
    return QStringLiteral("%1=%2\n").arg(deviceKey.toUpper(), enabled ? QStringLiteral("1") : QStringLiteral("0"));
}

QString SerialProtocol::modeCommand(const QString &modeKey)
{
    return QStringLiteral("MODE=%1\n").arg(modeKey.toUpper());
}
