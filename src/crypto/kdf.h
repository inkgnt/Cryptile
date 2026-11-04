#pragma once

#include "kdf_params.h"

#include <QString>


namespace cryptile_kdf {

bool deriveKey(const QString& password, const cryptile_kdf_params::KdfParams& params, std::uint8_t* pkey, std::size_t len);
bool hkdfExpand(const std::uint8_t* prk, std::size_t prk_len,
                const std::uint8_t* info, std::size_t info_len,
                std::uint8_t* out, std::size_t out_len);

}
