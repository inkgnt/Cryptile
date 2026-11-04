#include "kdf.h"

#include "crypto_params.h"

#include <QByteArray>
#include <QThread>

#include <algorithm>
#include <cstdint>
#include <memory>

#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/kdf.h>
#include <openssl/params.h>
#include <openssl/thread.h>

namespace {

using KdfPtr    = std::unique_ptr<EVP_KDF, decltype(&EVP_KDF_free)>;
using KdfCtxPtr = std::unique_ptr<EVP_KDF_CTX, decltype(&EVP_KDF_CTX_free)>;

bool runKdf(const char* name, const OSSL_PARAM* params, std::uint8_t* out, std::size_t out_len)
{
    KdfPtr kdf(EVP_KDF_fetch(nullptr, name, nullptr), &EVP_KDF_free);
    if (!kdf)
        return false;

    KdfCtxPtr ctx(EVP_KDF_CTX_new(kdf.get()), &EVP_KDF_CTX_free);
    return ctx && EVP_KDF_derive(ctx.get(), out, out_len, params) == 1;
}

}

namespace cryptile_kdf {

bool deriveKey(const QString& password, const cryptile_kdf_params::KdfParams& params, std::uint8_t* pkey, std::size_t len) {
    if (!pkey || !len)
        return false;

    QByteArray utf8 = password.toUtf8();

    std::uint32_t iter    = params.ops_limit;
    std::uint32_t memLimit     = params.mem_limit;
    std::uint32_t lanes   = params.lanes;
    std::uint32_t threads = std::min(lanes, static_cast<std::uint32_t>(QThread::idealThreadCount()));
    std::uint32_t version = 0x13;

    if (threads > 1 && OSSL_set_max_threads(nullptr, threads) != 1)
        threads = 1;

    const OSSL_PARAM kdf_params[] = {
        OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_PASSWORD, utf8.data(), static_cast<std::size_t>(utf8.size())),
        OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_SALT, const_cast<std::uint8_t*>(params.salt), sizeof params.salt),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ITER, &iter),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_MEMCOST, &memLimit),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_LANES, &lanes),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_THREADS, &threads),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_VERSION, &version),
        OSSL_PARAM_construct_end()
    };

    const bool ok = runKdf("ARGON2ID", kdf_params, pkey, len);

    return ok;
}

bool hkdfExpand(const std::uint8_t* prk, std::size_t prk_len,
                const std::uint8_t* info, std::size_t info_len,
                std::uint8_t* out, std::size_t out_len)
{
    if (!prk || prk_len != SHA256_SIZE || !info || !info_len || !out)
        return false;

    int mode = EVP_KDF_HKDF_MODE_EXPAND_ONLY;
    char digest[] = "SHA256";

    const OSSL_PARAM params[] = {
        OSSL_PARAM_construct_int(OSSL_KDF_PARAM_MODE, &mode),
        OSSL_PARAM_construct_utf8_string(OSSL_KDF_PARAM_DIGEST, digest, 0),
        OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_KEY, const_cast<std::uint8_t*>(prk), prk_len),
        OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_INFO, const_cast<std::uint8_t*>(info), info_len),
        OSSL_PARAM_construct_end()
    };

    return runKdf("HKDF", params, out, out_len);
}

}
