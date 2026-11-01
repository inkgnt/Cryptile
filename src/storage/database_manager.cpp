#include "database_manager.h"

#include <QDebug>
#include <QFile>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

DatabaseManager::~DatabaseManager()
{
    closeDatabase();
}

int DatabaseManager::createDatabase(const QString& dbPath, const std::uint8_t* pkey, std::size_t key_len)
{
    if (!pkey || !key_len || QFile::exists(dbPath))
        return SQLITE_MISUSE;

    int rc = sqlite3_open_v2(dbPath.toUtf8().constData(), &m_db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);

    if (rc != SQLITE_OK) {
        qWarning() << "Can't open database:" << sqlite3_errmsg(m_db);
        closeDatabase();
        QFile::remove(dbPath);
        return rc;
    }

    rc = sqlite3_key(m_db, pkey, key_len);

    if (rc != SQLITE_OK)
    {
        qWarning() << "sqlite3_key failed:" << sqlite3_errmsg(m_db);
        closeDatabase();
        QFile::remove(dbPath);
        return rc;
    }

    rc = createTables();

    if (rc != SQLITE_OK)
    {
        closeDatabase();
        QFile::remove(dbPath);
        return rc;
    }

    rc = closeDatabase();
    return rc;
}

int DatabaseManager::openDatabase(const QString& dbPath, const std::uint8_t* pkey, std::size_t key_len)
{
    if (!pkey || !key_len ) {
        return SQLITE_MISUSE;
    }

    int rc = sqlite3_open_v2(dbPath.toUtf8().constData(), &m_db, SQLITE_OPEN_READWRITE, nullptr);

    if (rc != SQLITE_OK) {
        qWarning() << "Can't open database:" << sqlite3_errmsg(m_db);
        closeDatabase();
        return rc;
    }

    rc = sqlite3_key(m_db, pkey, key_len);
    if (rc != SQLITE_OK) {
        qWarning() << "sqlite3_key failed:" << sqlite3_errmsg(m_db);
        closeDatabase();
        return rc;
    }

    sqlite3_stmt* stmt = nullptr;
    rc = sqlite3_prepare_v2(m_db, "SELECT count(*) FROM sqlite_master WHERE type = 'table' AND name = 'passwords';", -1, &stmt, nullptr);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW)
        rc = sqlite3_column_int(stmt, 0) == 1 ? SQLITE_OK : SQLITE_CORRUPT;
    sqlite3_finalize(stmt);

    if (rc != SQLITE_OK) {
        qWarning() << "Database check failed:" << sqlite3_errstr(rc);
        closeDatabase();
        return rc;
    }

    qDebug() << "Database opened successfully with SQLCipher:" << dbPath;
    return rc;
}

int DatabaseManager::closeDatabase()
{
    int rc = SQLITE_OK;
    if (m_db) {
        rc = sqlite3_close_v2(m_db);
        m_db = nullptr;
        qDebug() << "Database connection closed";
    }

    return rc;
}


//TODO
int DatabaseManager::createTables()
{
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS passwords (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            url TEXT NOT NULL,
            login BLOB NOT NULL,
            password BLOB NOT NULL
        );
    )";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(m_db, sql, nullptr, nullptr, &errMsg);

    if (rc != SQLITE_OK) {
        qWarning() << "Failed to create tables:" << errMsg;
        sqlite3_free(errMsg);
        return rc;
    }

    qDebug() << "Tables created successfully.";
    return rc;
}

int DatabaseManager::addRecord(const QString &url, const QByteArray &login, const QByteArray &encryptedPassword)
{
    const char* sql = "INSERT INTO passwords (url, login, password) VALUES (?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Prepare failed:" << sqlite3_errmsg(m_db);
        return rc;
    }

    sqlite3_bind_text(stmt, 1, url.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 2, login.constData(), login.size(), SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 3, encryptedPassword.constData(), encryptedPassword.size(), SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        qWarning() << "Failed to add record:" << sqlite3_errmsg(m_db);
        return rc;
    }

    qDebug() << "Record added successfully:" << url;
    return rc;
}

int DatabaseManager::deleteRecord(int id)
{
    const char* sql = "DELETE FROM passwords WHERE id = ?;";

    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        qWarning() << "Prepare failed:" << sqlite3_errmsg(m_db);
        return rc;
    }

    sqlite3_bind_int(stmt, 1, id);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        qWarning() << "Failed to delete record:" << sqlite3_errmsg(m_db);
        return rc;
    }

    qDebug() << "Record deleted successfully:" << id;
    return rc;
}

QList<DataRecord> DatabaseManager::getAllRecords() const
{
    QList<DataRecord> records;
    const char* sql = "SELECT id, url, login, password FROM passwords;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        qWarning() << "Prepare failed:" << sqlite3_errmsg(m_db);
        return records;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        DataRecord rec;
        rec.id       = sqlite3_column_int(stmt, 0);
        rec.url      = QString::fromUtf8((const char*)sqlite3_column_text(stmt, 1));
        rec.login    = QByteArray(reinterpret_cast<const char*>(sqlite3_column_blob(stmt, 2)),
                               sqlite3_column_bytes(stmt, 2));
        rec.password = QByteArray(reinterpret_cast<const char*>(sqlite3_column_blob(stmt, 3)),
                                  sqlite3_column_bytes(stmt, 3));

        records.append(rec);
    }

    sqlite3_finalize(stmt);
    qDebug() << "Total records retrieved:" << records.size();
    return records;
}
