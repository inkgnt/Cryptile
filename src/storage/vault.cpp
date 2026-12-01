#include "vault.h"

#include "common/paths.h"
#include "crypto/crypto.h"
#include "crypto/crypto_params.h"
#include "crypto/kdf.h"
#include "storage/database_crud.h"

#include <QDateTime>
#include <QDebug>
#include <QFile>

#include <cstring>
#include <string>
#include <memory>
#include <utility>

#include <openssl/rand.h>


namespace {

constexpr int DB_APPLICATION_ID = 0x43525950;

constexpr std::uint8_t DB_KEY_INFO[] = "cryptile-db-v1";
constexpr std::uint8_t KEK_INFO[]    = "cryptile-kek-v1";
constexpr std::uint8_t SECRET_AAD[]  = "cryptile-secret-v1";

constexpr std::size_t WRAPPED_KEY_SIZE = GCM_IV_SIZE + AES256_KEY_SIZE + GCM_TAG_SIZE;
constexpr std::size_t KEK_INFO_SIZE    = sizeof KEK_INFO - 1 + UUID_SIZE;
constexpr std::size_t SECRET_AAD_SIZE  = sizeof SECRET_AAD - 1 + UUID_SIZE + 1;


int dbResult(int rc)
{
    switch (rc) {
    case SQLITE_OK:       return VAULT_OK; break;
    case SQLITE_NOTFOUND: return VAULT_NOTFOUND; break;
    case SQLITE_MISUSE:   return VAULT_MISUSE; break;
    default:              return VAULT_DB; break;
    }
}


int cryptoResult(int rc)
{
    switch (rc) {
    case CRYPTO_OK:     return VAULT_OK;
    case CRYPTO_MISUSE: return VAULT_MISUSE;
    default:            return VAULT_CRYPTO;
    }
}


int initDb(sqlite3* db)
{
    const std::string sql = "PRAGMA application_id = " + std::to_string(DB_APPLICATION_ID) + ";";
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
    if (rc == SQLITE_OK)
        rc = cryptile_database_crud::createTable(db);
    return rc;
}

int checkDb(sqlite3* db)
{
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db, "PRAGMA application_id;", -1, &stmt, nullptr);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW)
        rc = sqlite3_column_int(stmt, 0) == DB_APPLICATION_ID ? SQLITE_OK : SQLITE_CORRUPT;
    sqlite3_finalize(stmt);
    return rc;
}

bool deriveKek(const std::uint8_t* key, const std::uint8_t* uuid, std::uint8_t* kek)
{
    std::uint8_t info[KEK_INFO_SIZE];
    std::memcpy(info, KEK_INFO, sizeof KEK_INFO - 1);
    std::memcpy(info + sizeof KEK_INFO - 1, uuid, UUID_SIZE);

    return cryptile_kdf::hkdfExpand(key, AES256_KEY_SIZE, info, sizeof info, kek, AES256_KEY_SIZE);
}

void secretAad(const std::uint8_t* uuid, std::uint8_t type, std::uint8_t* aad)
{
    std::memcpy(aad, SECRET_AAD, sizeof SECRET_AAD - 1);
    std::memcpy(aad + sizeof SECRET_AAD - 1, uuid, UUID_SIZE);
    aad[SECRET_AAD_SIZE - 1] = type;
}

int encrypt(const std::uint8_t* key, const std::uint8_t* aad, std::size_t aad_len,
              const std::uint8_t* in, std::size_t in_len, std::vector<std::uint8_t>& out)
{
    std::size_t len = 0;
    int rc = cryptile_aes::encrypt(key, AES256_KEY_SIZE, aad, aad_len, in, in_len, nullptr, len);
    if (rc != CRYPTO_OK)
        return rc;

    out.resize(len);
    return cryptile_aes::encrypt(key, AES256_KEY_SIZE, aad, aad_len, in, in_len, out.data(), len);
}

int decrypt(const std::uint8_t* key, const std::uint8_t* aad, std::size_t aad_len,
              const std::vector<std::uint8_t>& in, std::vector<std::uint8_t>& out)
{
    std::size_t len = 0;
    int rc = cryptile_aes::decrypt(key, AES256_KEY_SIZE, aad, aad_len, in.data(), in.size(), nullptr, len);
    if (rc != CRYPTO_OK)
        return rc;

    out.resize(len);
    return cryptile_aes::decrypt(key, AES256_KEY_SIZE, aad, aad_len, in.data(), in.size(), out.data(), len);
}

using cryptile_database_crud::SealedSecret;

int packSecret(const std::uint8_t* key, const std::array<std::uint8_t, UUID_SIZE>& uuid, std::uint8_t type,
               const std::vector<std::uint8_t>& plain, SealedSecret& sealed)
{
    std::unique_ptr<std::uint8_t[]> kek(new std::uint8_t[AES256_KEY_SIZE]);
    std::unique_ptr<std::uint8_t[]> cek(new std::uint8_t[AES256_KEY_SIZE]);
    std::uint8_t aad[SECRET_AAD_SIZE];

    if (!deriveKek(key, uuid.data(), kek.get()) || RAND_bytes(cek.get(), AES256_KEY_SIZE) != 1)
        return CRYPTO_ERROR;
    secretAad(uuid.data(), type, aad);

    int rc = encrypt(kek.get(), uuid.data(), uuid.size(), cek.get(), AES256_KEY_SIZE, sealed.wrapped_scek);
    if (rc != CRYPTO_OK)
        return rc;

    return encrypt(cek.get(), aad, sizeof aad, plain.data(), plain.size(), sealed.ciphertext);
}

int openSecret(const std::uint8_t* key, const std::array<std::uint8_t, UUID_SIZE>& uuid, std::uint8_t type,
               const SealedSecret& sealed, std::vector<std::uint8_t>& plain)
{
    if (sealed.wrapped_scek.size() != WRAPPED_KEY_SIZE)
        return CRYPTO_AUTH;

    std::unique_ptr<std::uint8_t[]> kek(new std::uint8_t[AES256_KEY_SIZE]);
    std::unique_ptr<std::uint8_t[]> scek(new std::uint8_t[AES256_KEY_SIZE]);
    std::uint8_t aad[SECRET_AAD_SIZE];

    if (!deriveKek(key, uuid.data(), kek.get()))
        return CRYPTO_ERROR;
    secretAad(uuid.data(), type, aad);

    std::size_t scek_len = AES256_KEY_SIZE;
    int rc = cryptile_aes::decrypt(kek.get(), AES256_KEY_SIZE, uuid.data(), uuid.size(),
                                   sealed.wrapped_scek.data(), sealed.wrapped_scek.size(), scek.get(), scek_len);
    if (rc != CRYPTO_OK)
        return rc;

    return decrypt(scek.get(), aad, sizeof aad, sealed.ciphertext, plain);
}

}


Vault::~Vault()
{
    close();
}


bool Vault::isDbExists()
{
    return QFile::exists(dataPath(DB_FILE_NAME));
}


int Vault::setup(const QString& password)
{
    if (m_db || m_key || password.isEmpty())
        return VAULT_MISUSE;
    if (isDbExists())
        return VAULT_EXISTS;

    cryptile_kdf_params::KdfParams params;

    std::unique_ptr<std::uint8_t[]> key(new std::uint8_t[AES256_KEY_SIZE]);

    if (!cryptile_kdf_params::newKdfParams(params)
        || !cryptile_kdf::deriveKey(password, params, key.get(), AES256_KEY_SIZE))
        return VAULT_CRYPTO;

    const QString kdf_path = dataPath(KDF_FILE_NAME);
    if (!cryptile_kdf_params::saveKdfParams(kdf_path, params)) {
        QFile::remove(kdf_path);
        return VAULT_IO;
    }

    int rc = setKey(key.get(), AES256_KEY_SIZE);
    if (rc == VAULT_OK)
        rc = open(true);

    close();

    if (rc != VAULT_OK)
        QFile::remove(kdf_path);
    return rc;
}


int Vault::unlock(const QString& password)
{
    if (m_db || m_key || password.isEmpty())
        return VAULT_MISUSE;

    cryptile_kdf_params::KdfParams params;
    if (!isDbExists() || !cryptile_kdf_params::loadKdfParams(dataPath(KDF_FILE_NAME), params))
        return VAULT_IO;

    std::unique_ptr<std::uint8_t[]> key(new std::uint8_t[AES256_KEY_SIZE]);
    if (!cryptile_kdf::deriveKey(password, params, key.get(), AES256_KEY_SIZE))
        return VAULT_CRYPTO;

    int rc = setKey(key.get(), AES256_KEY_SIZE);
    if (rc == VAULT_OK)
        rc = open(false);
    if (rc != VAULT_OK)
        close();

    return rc;
}


void Vault::close()
{
    if (m_db) {
        sqlite3_close_v2(m_db);
        m_db = nullptr;
    }

    delete[] m_key;
    m_key = nullptr;
}


int Vault::createRecord(cryptile_tag::RecordType type,
                        const std::vector<std::uint8_t>& nonsecret, const std::vector<std::uint8_t>& secret)
{
    if (!m_db)
        return VAULT_MISUSE;

    cryptile_database_crud::DbRecord record;

    if (RAND_bytes(record.meta.uuid.data(), UUID_SIZE) != 1)
        return VAULT_CRYPTO;

    record.meta.type = type;
    record.meta.created_at = record.meta.updated_at = record.meta.last_accessed_at = QDateTime::currentMSecsSinceEpoch();
    record.meta.nonsecret = nonsecret;

    int rc = cryptoResult(packSecret(m_key, record.meta.uuid, static_cast<std::uint8_t>(type), secret, record.sealed));
    if (rc != VAULT_OK)
        return rc;

    rc = dbResult(cryptile_database_crud::createRecord(m_db, record));
    if (rc == VAULT_OK)
        emit recordChanged(record.meta);

    return rc;
}


int Vault::updateRecord(const std::array<std::uint8_t, UUID_SIZE>& uuid, cryptile_tag::RecordType type,
                        const std::vector<std::uint8_t>& nonsecret, const std::vector<std::uint8_t>& secret)
{
    if (!m_db)
        return VAULT_MISUSE;

    cryptile_database_crud::DbRecord record;

    int rc = getRecordMeta(uuid, record.meta);
    if (rc != VAULT_OK)
        return rc;

    if (record.meta.type != type)
        return VAULT_MISUSE;

    record.meta.last_accessed_at = record.meta.updated_at = QDateTime::currentMSecsSinceEpoch();
    record.meta.nonsecret = nonsecret;

    rc = cryptoResult(packSecret(m_key, uuid, static_cast<std::uint8_t>(type), secret, record.sealed));
    if (rc != VAULT_OK)
        return rc;

    rc = dbResult(cryptile_database_crud::updateRecord(m_db, record));
    if (rc == VAULT_OK)
        emit recordChanged(record.meta);

    return rc;
}


int Vault::updateFavorite(const std::array<std::uint8_t, UUID_SIZE>& uuid, bool favorite)
{
    if (!m_db)
        return VAULT_MISUSE;

    cryptile_record::RecordMeta meta;
    int rc = getRecordMeta(uuid, meta);
    if (rc != VAULT_OK)
        return rc;

    rc = dbResult(cryptile_database_crud::updateFavorite(m_db, uuid, favorite));
    if (rc != VAULT_OK)
        return rc;

    meta.favorite = favorite;
    emit recordChanged(meta);

    return rc;
}


int Vault::getRecordMeta(const std::array<std::uint8_t, UUID_SIZE>& uuid, cryptile_record::RecordMeta& out)
{
    if (!m_db)
        return VAULT_MISUSE;

    return dbResult(cryptile_database_crud::getRecordMeta(m_db, uuid, out));
}


int Vault::getRecord(const std::array<std::uint8_t, UUID_SIZE>& uuid, cryptile_record::RecordMeta& meta, std::vector<std::uint8_t>& secret)
{
    if (!m_db)
        return VAULT_MISUSE;

    cryptile_database_crud::DbRecord record;
    int rc = dbResult(cryptile_database_crud::getRecord(m_db, uuid, record));
    if (rc != VAULT_OK)
        return rc;

    std::vector<std::uint8_t> plain;
    rc = cryptoResult(openSecret(m_key, record.meta.uuid, static_cast<std::uint8_t>(record.meta.type),
                                 record.sealed, plain));
    if (rc != VAULT_OK)
        return rc;

    const std::int64_t now = QDateTime::currentMSecsSinceEpoch();
    if (dbResult(cryptile_database_crud::updateLastAccessedAt(m_db, uuid, now)) == VAULT_OK) {
        record.meta.last_accessed_at = now;
        emit recordChanged(record.meta);
    }

    meta = std::move(record.meta);
    secret = std::move(plain);

    return rc;
}


int Vault::getAllRecordMeta(std::vector<cryptile_record::RecordMeta>& out)
{
    if (!m_db)
        return VAULT_MISUSE;

    return dbResult(cryptile_database_crud::getAllRecordMeta(m_db, out));
}


int Vault::deleteRecord(const std::array<std::uint8_t, UUID_SIZE>& uuid)
{
    if (!m_db)
        return VAULT_MISUSE;

    int rc = dbResult(cryptile_database_crud::deleteRecord(m_db, uuid));
    if (rc == VAULT_OK)
        emit recordDeleted(uuid);

    return rc;
}


int Vault::open(bool create)
{
    std::unique_ptr<std::uint8_t[]> db_key(new std::uint8_t[AES256_KEY_SIZE]);
    if (!m_key || !cryptile_kdf::hkdfExpand(m_key, AES256_KEY_SIZE,
                                            DB_KEY_INFO, sizeof DB_KEY_INFO - 1,
                                            db_key.get(), AES256_KEY_SIZE))
        return VAULT_CRYPTO;

    const QString path = dataPath(DB_FILE_NAME);

    sqlite3* db = nullptr;
    int rc = sqlite3_open_v2(path.toUtf8().constData(), &db,
                             create ? SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE : SQLITE_OPEN_READWRITE,
                             nullptr);

    if (rc == SQLITE_OK)
        rc = sqlite3_key(db, db_key.get(), AES256_KEY_SIZE);
    if (rc == SQLITE_OK)
        rc = sqlite3_exec(db, "PRAGMA kdf_iter = 1;", nullptr, nullptr, nullptr);
    if (rc == SQLITE_OK)
        rc = create ? initDb(db) : checkDb(db);

    if (rc != SQLITE_OK) {
        qWarning() << "Can't open database:" << sqlite3_errstr(rc);
        sqlite3_close_v2(db);
        if (create)
            QFile::remove(path);
        return rc == SQLITE_NOTADB ? VAULT_WRONG_KEY : VAULT_DB;
    }

    m_db = db;
    return VAULT_OK;
}


int Vault::setKey(std::uint8_t* key, std::size_t len)
{
    if (m_key)
        qFatal("Vault::setKey: key is already set");

    if (!key || len != AES256_KEY_SIZE)
        return VAULT_MISUSE;

    m_key = new std::uint8_t[AES256_KEY_SIZE];
    std::memcpy(m_key, key, AES256_KEY_SIZE);
    return VAULT_OK;
}
