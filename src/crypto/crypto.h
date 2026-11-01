#pragma once

#include <QString>
#include <QFile>

#define CRYPTILE_SUCCESS 0

int encrypt(std::uint8_t* in, std::size_t in_len,
            std::uint8_t* out, std::size_t out_len,
            std::uint8_t* pkey, std::size_t key_size,
            std::uint8_t* piv, std::size_t iv_size);

int decrypt(std::uint8_t* in, std::size_t in_len,
            std::uint8_t* out, std::size_t out_len,
            std::uint8_t* pkey, std::size_t key_size,
            std::uint8_t* piv, std::size_t iv_size);

