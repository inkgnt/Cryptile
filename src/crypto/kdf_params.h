#pragma once

#include "crypto_params.h"

#include <cstdint>
#include <QString>

struct KdfParams {
    std::uint64_t ops_limit;
    std::uint64_t mem_limit;
    std::uint8_t  salt[DB_SALT_SIZE];
};

bool newKdfParams(KdfParams& params);
bool saveKdfParams(const QString& path, const KdfParams& params);
bool loadKdfParams(const QString& path, KdfParams& params);