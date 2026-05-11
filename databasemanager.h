#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include "models.h"

#include <QDateTime>
#include <QObject>
#include <QSqlDatabase>
#include <QVector>

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    bool initialize();
    QString lastError() const;
    QString databasePath() const;

    bool validateUser(const QString &username, const QString &password);
    bool insertSensorLog(const SensorData &data);
    bool insertDeviceEvent(const QString &deviceName, bool targetState, const QString &source);
    QVector<SensorData> recentSensorLogs(int hours = 24, int limit = 500);
    bool clearDemoData();

private:
    bool createTables();
    bool ensureDefaultUser();
    QString passwordHash(const QString &password) const;

    QSqlDatabase m_db;
    QString m_connectionName;
    QString m_lastError;
    QString m_databasePath;
};

#endif // DATABASEMANAGER_H
