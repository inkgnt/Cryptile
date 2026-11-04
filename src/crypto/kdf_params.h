#pragma once

#include "crypto_params.h"

#include <cstdint>
#include <QString>

namespace cryptile_kdf_params {

struct KdfParams {
    std::uint32_t ops_limit;
    std::uint32_t mem_limit;
    std::uint32_t lanes;
    std::uint8_t  salt[SALT_SIZE];
};

bool newKdfParams(KdfParams& params);
bool saveKdfParams(const QString& path, const KdfParams& params);
bool loadKdfParams(const QString& path, KdfParams& params);

}
