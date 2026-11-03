#pragma once


#include <cstdint>
#include <cstddef>


#define CRYPTO_OK 0
#define CRYPTO_MISUSE 1
#define CRYPTO_ERROR 2
#define CRYPTO_AUTH 3

namespace cryptile_aes {

int encrypt(const std::uint8_t* key, std::size_t key_len,
            const std::uint8_t* aad, std::size_t aad_len,
            const std::uint8_t* in, std::size_t in_len,
            std::uint8_t* out, std::size_t& out_len);


int decrypt(const std::uint8_t* key, std::size_t key_len,
            const std::uint8_t* aad, std::size_t aad_len,
            const std::uint8_t* in, std::size_t in_len,
            std::uint8_t* out, std::size_t& out_len);

}
