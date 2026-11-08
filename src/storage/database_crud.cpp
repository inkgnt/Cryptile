#include "database_crud.h"

#include <cstring>
#include <utility>

namespace {

using namespace cryptile_database_crud;

int bindBlob(sqlite3_stmt* stmt, int i, const std::vector<std::uint8_t>& v) {
    if (v.empty())
        return sqlite3_bind_zeroblob(stmt, i, 0);
    return sqlite3_bind_blob(stmt, i, v.data(), static_cast<int>(v.size()), SQLITE_STATIC);
}

int bindUuid(sqlite3_stmt* stmt, int i, const std::array<std::uint8_t, UUID_SIZE>& uuid) {
    return sqlite3_bind_blob(stmt, i, uuid.data(), static_cast<int>(uuid.size()), SQLITE_STATIC);
}

void readBlob(sqlite3_stmt* stmt, int i, std::vector<std::uint8_t>& v)
{
    const auto* p = static_cast<const std::uint8_t*>(sqlite3_column_blob(stmt, i));
    const int n = sqlite3_column_bytes(stmt, i);
    if (n == 0) {
        v.clear();
        return;
    }
    v.assign(p, p + n);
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

    meta.created_at     = sqlite3_column_int64(stmt, 2);
    meta.updated_at     = sqlite3_column_int64(stmt, 3);
    meta.last_access_at = sqlite3_column_int64(stmt, 4);
    meta.favorite       = sqlite3_column_int(stmt, 5) != 0;
    readBlob(stmt, 6, meta.nonsecret);
    return SQLITE_OK;
}

void readSealed(sqlite3_stmt* stmt, SealedSecret& sealed)
{
    readBlob(stmt, 7, sealed.wrapped_scek);
    readBlob(stmt, 8, sealed.ciphertext);
}

int finish(sqlite3* db, sqlite3_stmt* stmt) {
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE)
        return rc;
    return sqlite3_changes(db) ? SQLITE_OK : SQLITE_NOTFOUND;
}

int selectByUuid(sqlite3* db, const char* sql, const std::array<std::uint8_t, UUID_SIZE>& uuid,
                 RecordMeta& meta, SealedSecret* sealed)
{
    if (!db)
        return SQLITE_MISUSE;

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    rc = bindUuid(stmt, 1, uuid);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW) {
        rc = readMeta(stmt, meta);
        if (rc == SQLITE_OK && sealed)
            readSealed(stmt, *sealed);
    } else if (rc == SQLITE_DONE) {
        rc = SQLITE_NOTFOUND;
    }

    const int finalize_rc = sqlite3_finalize(stmt);
    return rc != SQLITE_OK ? rc : finalize_rc;
}

}

namespace cryptile_database_crud {

int createRecordsTable(sqlite3* db) {
    return sqlite3_exec(db, R"(
        CREATE TABLE IF NOT EXISTS records (
            uuid           BLOB    PRIMARY KEY NOT NULL,
            type           INTEGER NOT NULL,
            created_at     INTEGER NOT NULL,
            updated_at     INTEGER NOT NULL,
            last_access_at INTEGER NOT NULL,
            nonsecret      BLOB    NOT NULL,
            wrapped_scek   BLOB    NOT NULL,
            secret         BLOB    NOT NULL,
            favorite       BOOLEAN NOT NULL DEFAULT FALSE
                           CHECK (favorite IN (FALSE, TRUE))
        );
    )", nullptr, nullptr, nullptr);
}

int insertRecord(sqlite3* db, const DbRecord& record) {
    const RecordMeta& meta = record.meta;
    if (!db || !cryptile_tag::findScheme(meta.type))
        return SQLITE_MISUSE;

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db,
                                "INSERT INTO records "
                                "(uuid, type, created_at, updated_at, last_access_at, favorite, nonsecret, wrapped_scek, secret) "
                                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);",
                                -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    bindUuid(stmt, 1, meta.uuid);
    sqlite3_bind_int(stmt, 2, static_cast<int>(meta.type));
    sqlite3_bind_int64(stmt, 3, meta.created_at);
    sqlite3_bind_int64(stmt, 4, meta.updated_at);
    sqlite3_bind_int64(stmt, 5, meta.last_access_at);
    sqlite3_bind_int(stmt, 6, meta.favorite);
    bindBlob(stmt, 7, meta.nonsecret);
    bindBlob(stmt, 8, record.sealed.wrapped_scek);
    bindBlob(stmt, 9, record.sealed.ciphertext);

    return finish(db, stmt);
}

int getRecordMeta(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, RecordMeta& out)
{
    RecordMeta meta;
    const int rc = selectByUuid(db,
                                "SELECT uuid, type, created_at, updated_at, last_access_at, favorite, nonsecret "
                                "FROM records WHERE uuid = ?;",
                                uuid, meta, nullptr);
    if (rc == SQLITE_OK)
        out = std::move(meta);
    return rc;
}

int getRecord(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, DbRecord& out)
{
    DbRecord record;
    const int rc = selectByUuid(db,
                                "SELECT uuid, type, created_at, updated_at, last_access_at, favorite, nonsecret, "
                                "wrapped_scek, secret "
                                "FROM records WHERE uuid = ?;",
                                uuid, record.meta, &record.sealed);
    if (rc == SQLITE_OK)
        out = std::move(record);
    return rc;
}

int listRecords(sqlite3* db, std::vector<RecordMeta>& out) {
    if (!db)
        return SQLITE_MISUSE;

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db,
                                "SELECT uuid, type, created_at, updated_at, last_access_at, favorite, nonsecret "
                                "FROM records "
                                "ORDER BY favorite DESC, last_access_at DESC, uuid ASC;",
                                -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    std::vector<RecordMeta> records;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        RecordMeta meta;
        rc = readMeta(stmt, meta);
        if (rc != SQLITE_OK)
            break;
        records.push_back(std::move(meta));
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE)
        return rc;

    out = std::move(records);
    return SQLITE_OK;
}

int updateRecord(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, std::int64_t updated_at,
                 const std::vector<std::uint8_t>& nonsecret, const SealedSecret& sealed)
{
    if (!db)
        return SQLITE_MISUSE;

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db,
                                "UPDATE records SET updated_at = ?, nonsecret = ?, wrapped_scek = ?, secret = ? "
                                "WHERE uuid = ?;",
                                -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    sqlite3_bind_int64(stmt, 1, updated_at);
    bindBlob(stmt, 2, nonsecret);
    bindBlob(stmt, 3, sealed.wrapped_scek);
    bindBlob(stmt, 4, sealed.ciphertext);
    bindUuid(stmt, 5, uuid);
    return finish(db, stmt);
}

int touchRecord(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, std::int64_t last_access_at) {
    if (!db)
        return SQLITE_MISUSE;

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db,
                                "UPDATE records SET last_access_at = ? WHERE uuid = ?;", -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    sqlite3_bind_int64(stmt, 1, last_access_at);
    bindUuid(stmt, 2, uuid);
    return finish(db, stmt);
}

int setFavorite(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, bool favorite)
{
    if (!db)
        return SQLITE_MISUSE;

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db,
                                "UPDATE records SET favorite = ? WHERE uuid = ?;",
                                -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    rc = sqlite3_bind_int(stmt, 1, favorite);
    if (rc == SQLITE_OK)
        rc = bindUuid(stmt, 2, uuid);

    if (rc != SQLITE_OK) {
        sqlite3_finalize(stmt);
        return rc;
    }

    return finish(db, stmt);
}

int deleteRecord(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid) {
    if (!db)
        return SQLITE_MISUSE;

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db,
                                "DELETE FROM records WHERE uuid = ?;", -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
        return rc;

    bindUuid(stmt, 1, uuid);
    return finish(db, stmt);
}

}
