#ifndef MODELS_H
#define MODELS_H

#include <QDateTime>
#include <QString>

struct DeviceState
{
    bool fan = false;
    bool bedroomLight = false;
    bool livingLight = false;
    bool relay = false;
};

struct SensorData
{
    QDateTime timestamp = QDateTime::currentDateTime();
    double temperature = 0.0;
    double humidity = 0.0;
    int light = 0;
    bool personDetected = false;
    bool doorOpen = false;
    DeviceState devices;
    QString rawLine;
};

#endif // MODELS_H
