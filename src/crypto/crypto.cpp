#include "crypto.h"

#include "crypto_params.h"

#include <climits>
#include <memory>

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

namespace {

    using CipherCtx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;

}

namespace cryptile_aes {

int encrypt(const std::uint8_t* key, std::size_t key_len,
            const std::uint8_t* aad, std::size_t aad_len,
            const std::uint8_t* in, std::size_t in_len,
            std::uint8_t* out, std::size_t& out_len)
{
    if (in_len > INT_MAX || aad_len > INT_MAX)
        return CRYPTO_MISUSE;

    const std::size_t need = GCM_IV_SIZE + in_len + GCM_TAG_SIZE;
    const std::size_t old_out_len = out_len;
    out_len = need;

    if (!out)
        return CRYPTO_OK;

    if (!key || key_len != AES256_KEY_SIZE || need > old_out_len || (aad_len && !aad) || (in_len && !in))
        return CRYPTO_MISUSE;

    std::uint8_t* iv = out;
    std::uint8_t* ct    = out + GCM_IV_SIZE;
    std::uint8_t* tag   = ct + in_len;

    if (RAND_bytes(iv, GCM_IV_SIZE) != 1)
        return CRYPTO_ERROR;

    CipherCtx ctx(EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
    int len = 0;

    if (!ctx
        || EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, key, iv) != 1
        || (aad_len && EVP_EncryptUpdate(ctx.get(), nullptr, &len, aad, static_cast<int>(aad_len)) != 1)
        || (in_len && EVP_EncryptUpdate(ctx.get(), ct, &len, in, static_cast<int>(in_len)) != 1)
        || EVP_EncryptFinal_ex(ctx.get(), ct + in_len, &len) != 1
        || EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, GCM_TAG_SIZE, tag) != 1)
        return CRYPTO_ERROR;

    return CRYPTO_OK;
}

int decrypt(const std::uint8_t* key, std::size_t key_len,
            const std::uint8_t* aad, std::size_t aad_len,
            const std::uint8_t* in, std::size_t in_len,
            std::uint8_t* out, std::size_t& out_len)
{
    if (!in || aad_len > INT_MAX)
        return CRYPTO_MISUSE;

    if (in_len < GCM_IV_SIZE + GCM_TAG_SIZE || in_len - GCM_IV_SIZE - GCM_TAG_SIZE > INT_MAX)
        return CRYPTO_AUTH;

    const std::size_t need = in_len - GCM_IV_SIZE - GCM_TAG_SIZE;
    const std::size_t old_out_len = out_len;
    out_len = need;

    if (!out && need)
        return CRYPTO_OK;

    if (!key || key_len != AES256_KEY_SIZE || need > old_out_len || (aad_len && !aad))
        return CRYPTO_MISUSE;

    const std::uint8_t* iv = in;
    const std::uint8_t* ct    = in + GCM_IV_SIZE;
    const std::uint8_t* tag   = ct + need;

    CipherCtx ctx(EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
    int len = 0;

    if (!ctx
        || EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, key, iv) != 1
        || (aad_len && EVP_DecryptUpdate(ctx.get(), nullptr, &len, aad, static_cast<int>(aad_len)) != 1)
        || (need && EVP_DecryptUpdate(ctx.get(), out, &len, ct, static_cast<int>(need)) != 1)
        || EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, GCM_TAG_SIZE,
                               const_cast<std::uint8_t*>(tag)) != 1) {
        if (need)
            OPENSSL_cleanse(out, need);
        return CRYPTO_ERROR;
    }

    if (EVP_DecryptFinal_ex(ctx.get(), out + need, &len) <= 0) {
        if (need)
            OPENSSL_cleanse(out, need);
        return CRYPTO_AUTH;
    }

    return CRYPTO_OK;
}

}
