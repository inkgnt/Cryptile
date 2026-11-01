#pragma once

#include "sqlite3.h"
#include "data_record.h"

#include <QObject>
#include <QString>
#include <QList>
#include <QByteArray>


class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager& instance();

    int createDatabase(const QString& dbPath, const std::uint8_t* pkey, std::size_t key_len);
    int openDatabase(const QString &dbPath, const std::uint8_t* pkey, std::size_t key_len);

    int closeDatabase();

    int createTables();
    int addRecord(const QString &url,
                   const QByteArray &login,
                   const QByteArray &encryptedPassword);

    int deleteRecord(int id);
    QList<DataRecord> getAllRecords() const;


private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    sqlite3* m_db = nullptr;
    QString  m_currentDbPath;
};
