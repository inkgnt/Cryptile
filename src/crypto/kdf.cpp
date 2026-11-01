#include "kdf.h"
#include <sodium.h>

bool deriveKey(const QString& password, const KdfParams& params, std::uint8_t* pkey, std::size_t len) {
    QByteArray utf8 = password.toUtf8();

    const int rc = crypto_pwhash(pkey, len,
                                 utf8.constData(), utf8.size(),
                                 params.salt,
                                 params.ops_limit, params.mem_limit,
                                 crypto_pwhash_ALG_ARGON2ID13);

    sodium_memzero(utf8.data(), utf8.size());
    return rc == 0;
}