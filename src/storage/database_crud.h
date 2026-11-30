#pragma once

#include "storage/record.h"

#include <cstdint>
#include <vector>

#include <sqlite3.h>

namespace cryptile_database_crud {

using cryptile_record::RecordMeta;

struct SealedSecret {
    std::vector<std::uint8_t> wrapped_scek;
    std::vector<std::uint8_t> ciphertext;
};

struct DbRecord {
    RecordMeta meta;
    SealedSecret sealed;
};

int createTable(sqlite3* db);
int createRecord(sqlite3* db, const DbRecord& record);

int updateRecord(sqlite3* db, const DbRecord& record);

int updateLastAccessedAt(sqlite3* db, const std::array<std::uint8_t, UUID_SIZE>& uuid, std::int64_t last_access_at);
int updateFavorite(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, bool favorite);

int getRecordMeta(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, RecordMeta& out);
int getAllRecordMeta(sqlite3* db, std::vector<RecordMeta>& out);
int getRecord(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, DbRecord& out);

int deleteRecord(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid);

}
