#include "databasemanager.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent),
      m_connectionName(QStringLiteral("smart_home_connection_%1").arg(reinterpret_cast<quintptr>(this)))
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool DatabaseManager::initialize()
{
    m_databasePath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("smarthome.db"));
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(m_databasePath);

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        return false;
    }

    QSqlQuery pragma(m_db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));

    return createTables() && ensureDefaultUser();
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

QString DatabaseManager::databasePath() const
{
    return m_databasePath;
}

bool DatabaseManager::validateUser(const QString &username, const QString &password)
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT password_hash FROM users WHERE username = ?"));
    query.addBindValue(username.trimmed());

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }

    if (!query.next()) {
        return false;
    }

    return query.value(0).toString() == passwordHash(password);
}

bool DatabaseManager::insertSensorLog(const SensorData &data)
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO sensor_logs "
        "(created_at, temperature, humidity, light, person_detected, door_open, fan, bedroom_light, living_light, relay) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(data.timestamp.toString(Qt::ISODate));
    query.addBindValue(data.temperature);
    query.addBindValue(data.humidity);
    query.addBindValue(data.light);
    query.addBindValue(data.personDetected ? 1 : 0);
    query.addBindValue(data.doorOpen ? 1 : 0);
    query.addBindValue(data.devices.fan ? 1 : 0);
    query.addBindValue(data.devices.bedroomLight ? 1 : 0);
    query.addBindValue(data.devices.livingLight ? 1 : 0);
    query.addBindValue(data.devices.relay ? 1 : 0);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::insertDeviceEvent(const QString &deviceName, bool targetState, const QString &source)
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO device_events (created_at, device_name, target_state, source) "
        "VALUES (?, ?, ?, ?)"));
    query.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    query.addBindValue(deviceName);
    query.addBindValue(targetState ? 1 : 0);
    query.addBindValue(source);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

QVector<SensorData> DatabaseManager::recentSensorLogs(int hours, int limit)
{
    QVector<SensorData> rows;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT created_at, temperature, humidity, light, person_detected, door_open, "
        "fan, bedroom_light, living_light, relay "
        "FROM sensor_logs "
        "WHERE created_at >= ? "
        "ORDER BY created_at DESC "
        "LIMIT ?"));
    query.addBindValue(QDateTime::currentDateTime().addSecs(-hours * 3600).toString(Qt::ISODate));
    query.addBindValue(limit);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return rows;
    }

    while (query.next()) {
        SensorData data;
        data.timestamp = QDateTime::fromString(query.value(0).toString(), Qt::ISODate);
        data.temperature = query.value(1).toDouble();
        data.humidity = query.value(2).toDouble();
        data.light = query.value(3).toInt();
        data.personDetected = query.value(4).toInt() != 0;
        data.doorOpen = query.value(5).toInt() != 0;
        data.devices.fan = query.value(6).toInt() != 0;
        data.devices.bedroomLight = query.value(7).toInt() != 0;
        data.devices.livingLight = query.value(8).toInt() != 0;
        data.devices.relay = query.value(9).toInt() != 0;
        rows.append(data);
    }

    return rows;
}

bool DatabaseManager::clearDemoData()
{
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("DELETE FROM sensor_logs"))) {
        m_lastError = query.lastError().text();
        return false;
    }
    if (!query.exec(QStringLiteral("DELETE FROM device_events"))) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_db);
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS users ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "username TEXT NOT NULL UNIQUE,"
            "password_hash TEXT NOT NULL,"
            "created_at TEXT NOT NULL)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS sensor_logs ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "created_at TEXT NOT NULL,"
            "temperature REAL NOT NULL,"
            "humidity REAL NOT NULL,"
            "light INTEGER NOT NULL,"
            "person_detected INTEGER NOT NULL,"
            "door_open INTEGER NOT NULL,"
            "fan INTEGER NOT NULL DEFAULT 0,"
            "bedroom_light INTEGER NOT NULL DEFAULT 0,"
            "living_light INTEGER NOT NULL DEFAULT 0,"
            "relay INTEGER NOT NULL DEFAULT 0)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS device_events ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "created_at TEXT NOT NULL,"
            "device_name TEXT NOT NULL,"
            "target_state INTEGER NOT NULL,"
            "source TEXT NOT NULL)")
    };

    for (const QString &statement : statements) {
        if (!query.exec(statement)) {
            m_lastError = query.lastError().text();
            return false;
        }
    }

    return true;
}

bool DatabaseManager::ensureDefaultUser()
{
    QSqlQuery countQuery(m_db);
    if (!countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM users"))) {
        m_lastError = countQuery.lastError().text();
        return false;
    }
    countQuery.next();
    if (countQuery.value(0).toInt() > 0) {
        return true;
    }

    QSqlQuery insert(m_db);
    insert.prepare(QStringLiteral("INSERT INTO users (username, password_hash, created_at) VALUES (?, ?, ?)"));
    insert.addBindValue(QStringLiteral("admin"));
    insert.addBindValue(passwordHash(QStringLiteral("123456")));
    insert.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));

    if (!insert.exec()) {
        m_lastError = insert.lastError().text();
        return false;
    }
    return true;
}

QString DatabaseManager::passwordHash(const QString &password) const
{
    const QByteArray hash = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toHex());
}
