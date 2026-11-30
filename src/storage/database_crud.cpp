#include "database_crud.h"

#include <cstring>
#include <utility>


namespace {


using namespace cryptile_database_crud;

struct Statement
{
    sqlite3_stmt* handle = nullptr;

    Statement() = default;
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    ~Statement() { sqlite3_finalize(handle); }
};


int bindBlob(sqlite3_stmt* stmt, int i, const std::vector<std::uint8_t>& v) {
    if (v.empty())
        return sqlite3_bind_zeroblob(stmt, i, 0);
    return sqlite3_bind_blob64(stmt, i, v.data(), v.size(), SQLITE_STATIC);
}


int bindUuid(sqlite3_stmt* stmt, int i, const std::array<std::uint8_t, UUID_SIZE>& uuid) {
    return sqlite3_bind_blob(stmt, i, uuid.data(), UUID_SIZE, SQLITE_STATIC);
}


int readBlob(sqlite3_stmt* stmt, int i, std::vector<std::uint8_t>& v)
{
    const auto* p = static_cast<const std::uint8_t*>(sqlite3_column_blob(stmt, i));
    const int n = sqlite3_column_bytes(stmt, i);

    if (n > 0 && !p)
        return SQLITE_NOMEM;

    v.assign(p, p + n);
    return SQLITE_OK;
}


int readMeta(sqlite3_stmt* stmt, RecordMeta& meta)
{
    const void* uuid = sqlite3_column_blob(stmt, 0);
    if (!uuid || sqlite3_column_bytes(stmt, 0) != UUID_SIZE)
        return SQLITE_CORRUPT;
    std::memcpy(meta.uuid.data(), uuid, UUID_SIZE);

    const int type = sqlite3_column_int(stmt, 1);

    if (!cryptile_tag::findScheme(type))
        return SQLITE_CORRUPT;

    meta.type = static_cast<cryptile_tag::RecordType>(type);

    meta.created_at         = sqlite3_column_int64(stmt, 2);
    meta.updated_at         = sqlite3_column_int64(stmt, 3);
    meta.last_accessed_at   = sqlite3_column_int64(stmt, 4);
    meta.favorite           = sqlite3_column_int(stmt, 5) != 0;

    return readBlob(stmt, 6, meta.nonsecret);
}


int readRecord(sqlite3_stmt* stmt, DbRecord& record) {

    int rc = readMeta(stmt, record.meta);
    if (rc == SQLITE_OK) rc = readBlob(stmt, 7, record.sealed.wrapped_scek);
    if (rc == SQLITE_OK) rc = readBlob(stmt, 8, record.sealed.ciphertext);

    return rc;
}

template <typename Row>
int selectByUuid(sqlite3* db, const char* sql, const std::array<std::uint8_t, UUID_SIZE>& uuid,
                 Row& row, int (*read)(sqlite3_stmt*, Row&))
{
    if (!db)
        return SQLITE_MISUSE;

    Statement stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt.handle, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    rc = bindUuid(stmt.handle, 1, uuid);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(stmt.handle);

    if (rc == SQLITE_ROW)
        rc = read(stmt.handle, row);
    else if (rc == SQLITE_DONE)
        rc = SQLITE_NOTFOUND;

    return rc;
}

int finish(sqlite3* db, sqlite3_stmt* stmt) {
    const int rc = sqlite3_step(stmt);

    if (rc != SQLITE_DONE)
        return rc;

    return sqlite3_changes(db) ? SQLITE_OK : SQLITE_NOTFOUND;
}

}


namespace cryptile_database_crud {

int createTable(sqlite3* db) {
    if (!db)
        return SQLITE_MISUSE;

    return sqlite3_exec(db, R"(
        CREATE TABLE IF NOT EXISTS records (
            uuid                BLOB    PRIMARY KEY NOT NULL,
            type                INTEGER NOT NULL,
            created_at          INTEGER NOT NULL,
            updated_at          INTEGER NOT NULL,
            last_accessed_at    INTEGER NOT NULL,
            favorite            BOOLEAN NOT NULL DEFAULT FALSE CHECK (favorite IN (FALSE, TRUE)),
            nonsecret           BLOB    NOT NULL,
            wrapped_scek        BLOB    NOT NULL,
            secret              BLOB    NOT NULL
        );
    )", nullptr, nullptr, nullptr);
}


int createRecord(sqlite3* db, const DbRecord& record) {
    if (!db || !cryptile_tag::findScheme(record.meta.type))
        return SQLITE_MISUSE;

    Statement stmt;
    int rc = sqlite3_prepare_v2(db,
                                "INSERT INTO records "
                                "(uuid, type, created_at, updated_at, last_accessed_at, favorite, nonsecret, wrapped_scek, secret) "
                                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);",
                                -1, &stmt.handle, nullptr);

    if (rc != SQLITE_OK)
        return rc;

    rc = bindUuid(stmt.handle, 1, record.meta.uuid);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt.handle, 2, static_cast<int>(record.meta.type));
    if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt.handle, 3, record.meta.created_at);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt.handle, 4, record.meta.updated_at);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt.handle, 5, record.meta.last_accessed_at);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt.handle, 6, record.meta.favorite);
    if (rc == SQLITE_OK) rc = bindBlob(stmt.handle, 7, record.meta.nonsecret);
    if (rc == SQLITE_OK) rc = bindBlob(stmt.handle, 8, record.sealed.wrapped_scek);
    if (rc == SQLITE_OK) rc = bindBlob(stmt.handle, 9, record.sealed.ciphertext);

    if (rc != SQLITE_OK)
        return rc;

    return finish(db, stmt.handle);
}


int updateRecord(sqlite3* db, const DbRecord& record)
{
    const SealedSecret& sealed = record.sealed;

    if (!db)
        return SQLITE_MISUSE;

    Statement stmt;
    int rc = sqlite3_prepare_v2(db,
                                "UPDATE records SET updated_at = ?, last_accessed_at = ?, nonsecret = ?, wrapped_scek = ?, secret = ? "
                                "WHERE uuid = ?;",
                                -1, &stmt.handle, nullptr);

    if (rc != SQLITE_OK)
        return rc;

    rc = sqlite3_bind_int64(stmt.handle, 1, record.meta.updated_at);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt.handle, 2, record.meta.last_accessed_at);
    if (rc == SQLITE_OK) rc = bindBlob(stmt.handle, 3, record.meta.nonsecret);
    if (rc == SQLITE_OK) rc = bindBlob(stmt.handle, 4, sealed.wrapped_scek);
    if (rc == SQLITE_OK) rc = bindBlob(stmt.handle, 5, sealed.ciphertext);
    if (rc == SQLITE_OK) rc = bindUuid(stmt.handle, 6, record.meta.uuid);

    if (rc != SQLITE_OK)
        return rc;

    return finish(db, stmt.handle);
}


int updateLastAccessedAt(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, std::int64_t last_accessed_at) {
    if (!db)
        return SQLITE_MISUSE;

    Statement stmt;
    int rc = sqlite3_prepare_v2(db,
                                "UPDATE records SET last_accessed_at = ? WHERE uuid = ?;", -1, &stmt.handle, nullptr);

    if (rc != SQLITE_OK)
        return rc;

    rc = sqlite3_bind_int64(stmt.handle, 1, last_accessed_at);
    if (rc == SQLITE_OK) rc = bindUuid(stmt.handle, 2, uuid);

    if (rc != SQLITE_OK)
        return rc;

    return finish(db, stmt.handle);
}


int updateFavorite(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, bool favorite)
{
    if (!db)
        return SQLITE_MISUSE;

    Statement stmt;
    int rc = sqlite3_prepare_v2(db,
                                "UPDATE records SET favorite = ? WHERE uuid = ?;",
                                -1, &stmt.handle, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    rc = sqlite3_bind_int(stmt.handle, 1, favorite);
    if (rc == SQLITE_OK) rc = bindUuid(stmt.handle, 2, uuid);

    if (rc != SQLITE_OK)
        return rc;

    return finish(db, stmt.handle);
}


int getAllRecordMeta(sqlite3* db, std::vector<RecordMeta>& out) {
    if (!db)
        return SQLITE_MISUSE;

    Statement stmt;
    int rc = sqlite3_prepare_v2(db,
                                "SELECT uuid, type, created_at, updated_at, last_accessed_at, favorite, nonsecret "
                                "FROM records "
                                "ORDER BY favorite DESC, last_accessed_at DESC, uuid ASC;",
                                -1, &stmt.handle, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    std::vector<RecordMeta> records;
    while ((rc = sqlite3_step(stmt.handle)) == SQLITE_ROW) {
        RecordMeta meta;
        rc = readMeta(stmt.handle, meta);
        if (rc != SQLITE_OK)
            break;
        records.push_back(std::move(meta));
    }

    if (rc != SQLITE_DONE)
        return rc;

    out = std::move(records);
    return SQLITE_OK;
}


int getRecordMeta(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, RecordMeta& out)
{
    RecordMeta meta;
    const int rc = selectByUuid(db,
                                "SELECT uuid, type, created_at, updated_at, last_accessed_at, favorite, nonsecret "
                                "FROM records WHERE uuid = ?;",
                                uuid, meta, readMeta);

    if (rc == SQLITE_OK)
        out = std::move(meta);

    return rc;
}


int getRecord(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, DbRecord& out)
{
    DbRecord record;
    const int rc = selectByUuid(db,
                          "SELECT uuid, type, created_at, updated_at, last_accessed_at, favorite, "
                          "nonsecret, wrapped_scek, secret "
                          "FROM records WHERE uuid = ?;",
                          uuid, record, readRecord);

    if (rc == SQLITE_OK)
        out = std::move(record);

    return rc;
}


int deleteRecord(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid) {
    if (!db)
        return SQLITE_MISUSE;

    Statement stmt;
    int rc = sqlite3_prepare_v2(db,
                                "DELETE FROM records WHERE uuid = ?;", -1, &stmt.handle, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    rc = bindUuid(stmt.handle, 1, uuid);
    if (rc != SQLITE_OK)
        return rc;

    return finish(db, stmt.handle);
}

}
