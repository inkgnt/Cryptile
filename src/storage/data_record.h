#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>
#include <span>

#include <QByteArray>
#include <QList>
#include <QString>

/*db_id(primary key, plain) | created_at(plain) | updated_at(plain) | last_access_at(plain) |
 * | object_id(plain, random, 32 byte) | type (plain, 1 byte) | ns_salt(plain, random, 32 bytes) | s_salt(plain, random, 32 bytes) |
 * | iv + aes256gcm_Knsd(NCEK) | iv + aes256gcm_Ksd(SCEK) | iv + aes256gcm_NCEK(nonsecret data) | iv + aes256gcm_SCEK(secret data)
 *
 * iv(nonce) - random, 12 bytes, iv is always stored in db before encrypted object
 * object_id (plain) - random, 32 bytes, generates on writing DataRecord to db
 * NCEK - random, 32 bytes, generates on writing DataRecord to db, encrypted using Knsd
 * SCEK - random, 32 bytes, generates on writing DataRecord to db, encrypted using Ksd
 * nonsecret data - json, encrypted using NCEK
 * secret data - json, encrypted using SCEK
 *
 * Knsd =
 *  = HKDF-SHA256 (
 * IKM = HMAC-SHA256-challenge(yubikey_key, SHA-256("vault-nonsecret-challenge-v1" + object_id))
 * salt = ns_salt
 * info = "nonsecret-kek-v1"
 * output length = 32 )
 *
 * Ksd =
 *  = HKDF-SHA256 (
 * IKM = HMAC-SHA256-challenge(yubikey_key, SHA-256("vault-secret-challenge-v1" + object_id))
 * salt = s_salt
 * info = "secret-kek-v1"
 * output length = 32 )
 */


struct DataRecord {
    qint64 id;
    QString url;
    QByteArray login;
    QByteArray password;
};


inline constexpr std::uint8_t secretBit = 0x80;

namespace data_record {


enum class RecordType : std::uint8_t {
    Credentials = 0,
    BankCard = 1,
    BillingAddress = 2
};

enum class TlvTag : std::uint8_t {
    //nonsecret
    title = 0x00,
    favorite = 0x01,
    url = 0x03,
    last_four_digits = 0x10,
    billing_address_uuid = 0x11,

    //nonsecret custom field
    extended_nonsecret = 0x7F,

    //secret
    login = 0x20 | secretBit,
    password = 0x21 | secretBit,
    notes = 0x22 | secretBit,
    card_number = 0x30 | secretBit,
    expiration = 0x31 | secretBit,
    cvv = 0x32 | secretBit,
    cardholder_name = 0x33 | secretBit,
    full_name = 0x40 | secretBit,
    country = 0x41 | secretBit,
    city = 0x42 | secretBit,
    address_line1 = 0x43 | secretBit,
    address_line2 = 0x44 | secretBit,
    state = 0x45 | secretBit,
    zip = 0x46 | secretBit,
    phone = 0x47 | secretBit,

    //secret custom field
    extended_secret = 0x7F | secretBit,
};

constexpr bool isSecret(TlvTag tag)
{
    return (static_cast<std::uint8_t>(tag) & secretBit) != 0;
}

struct TlvField {
    TlvTag tag;
    QString value;
    QString name;   // only for extended tags
};

struct RecordScheme {
    RecordType type;
    const char *name;
    std::span<const TlvTag> tags;
};



inline constexpr TlvTag credentialsTags[] = {
    TlvTag::title,
    TlvTag::url,
    TlvTag::login,
    TlvTag::password,
    TlvTag::notes,
};

inline constexpr TlvTag bankCardTags[] = {
    TlvTag::title,
    TlvTag::card_number,
    TlvTag::expiration,
    TlvTag::cvv,
    TlvTag::cardholder_name,
};

inline constexpr TlvTag billingAddressTags[] = {
    TlvTag::title,
    TlvTag::full_name,
    TlvTag::country,
    TlvTag::city,
    TlvTag::address_line1,
    TlvTag::address_line2,
    TlvTag::state,
    TlvTag::zip,
    TlvTag::phone,
};



constexpr inline RecordScheme schemes[] = {
    {RecordType::Credentials,    "Credentials",     credentialsTags},
    {RecordType::BankCard,       "Bank Card",       bankCardTags},
    {RecordType::BillingAddress, "Billing Address", billingAddressTags},
};

struct DataRecordView {
    std::array<std::uint8_t, 16> uuid{};
    RecordType type{};

    std::uint64_t created_at = 0;
    std::uint64_t updated_at = 0;
    std::uint64_t last_access_at = 0;

    QList<TlvField> nonsecret{};
    std::optional<QList<TlvField>> secret{};

};

}


namespace db_record {

//db
struct DbRecordNonSecret {
    std::array<std::uint8_t, 16> uuid;
    std::uint8_t type;

    std::uint64_t created_at;
    std::uint64_t updated_at;
    std::uint64_t last_access_at;

    std::array<std::uint8_t, 32> ns_salt;

    std::array<std::uint8_t, 12> iv_ncek;
    std::array<std::uint8_t, 48> encrypted_ncek;

    std::array<std::uint8_t, 12> iv_nonsecret;
    std::vector<std::uint8_t> encrypted_nonsecret;
};

struct DbRecordSecret {
    std::array<std::uint8_t, 16> uuid;

    std::array<std::uint8_t, 32> s_salt;

    std::array<std::uint8_t, 12> iv_scek;
    std::array<std::uint8_t, 48> encrypted_scek;

    std::array<std::uint8_t, 12> iv_secret;
    std::vector<std::uint8_t> encrypted_secret;
};

}
