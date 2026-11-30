#pragma once

#include "storage/record.h"
#include "crypto/crypto_params.h"
#include "storage/tags.h"

#include <sqlite3.h>
#include <QString>


#define VAULT_OK            0
#define VAULT_EXISTS        1
#define VAULT_MISUSE        2
#define VAULT_IO            3
#define VAULT_CRYPTO        4
#define VAULT_WRONG_KEY     5
#define VAULT_DB            6
#define VAULT_NOTFOUND      7


class Vault
{
public:
    Vault() = default;
    ~Vault();

    Vault(const Vault&) = delete;
    Vault& operator=(const Vault&) = delete;

    bool isDbExists();

    int setup(const QString& password);
    int unlock(const QString& password);

    void close();
    bool isOpen() const { return m_db != nullptr; }

    int createRecord(cryptile_tag::RecordType type,
                     const std::vector<std::uint8_t>& nonsecret, const std::vector<std::uint8_t>& secret,
                     cryptile_record::RecordMeta& out);

    int updateRecord(const std::array<std::uint8_t, UUID_SIZE>& uuid, cryptile_tag::RecordType type,
                     const std::vector<std::uint8_t>& nonsecret, const std::vector<std::uint8_t>& secret,
                     cryptile_record::RecordMeta& out);
    int updateFavorite(const std::array<std::uint8_t, UUID_SIZE>& uuid, bool favorite);

    int getRecordMeta(const std::array<std::uint8_t, UUID_SIZE>& uuid, cryptile_record::RecordMeta& out);
    int getAllRecordMeta(std::vector<cryptile_record::RecordMeta>& out);

    int getRecord(const std::array<std::uint8_t, UUID_SIZE>& uuid,
                  cryptile_record::RecordMeta& meta, std::vector<std::uint8_t>& secret);

    int deleteRecord(const std::array<std::uint8_t, UUID_SIZE>& uuid);


private:
    sqlite3* m_db = nullptr;
    std::uint8_t* m_key = nullptr;

    int open(bool create);
    int setKey(std::uint8_t* key, std::size_t len);
};
