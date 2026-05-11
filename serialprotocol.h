#ifndef SERIALPROTOCOL_H
#define SERIALPROTOCOL_H

#include "models.h"

#include <QString>

class SerialProtocol
{
public:
    static bool parseSensorFrame(const QString &line, SensorData *data, QString *errorMessage = nullptr);
    static QString deviceCommand(const QString &deviceKey, bool enabled);
    static QString modeCommand(const QString &modeKey);
};

#endif // SERIALPROTOCOL_H
