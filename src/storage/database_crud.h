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

int createRecordsTable(sqlite3* db);

int insertRecord(sqlite3* db, const DbRecord& record);

int getRecordMeta(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, RecordMeta& out);
int getRecord(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, DbRecord& out);
int listRecords(sqlite3* db, std::vector<RecordMeta>& out);

int updateRecord(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, std::int64_t updated_at,
                 const std::vector<std::uint8_t>& nonsecret, const SealedSecret& sealed);
int touchRecord(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, std::int64_t last_access_at);
int setFavorite(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid, bool favorite);
int deleteRecord(sqlite3* db, const std::array<uint8_t, UUID_SIZE>& uuid);

}
