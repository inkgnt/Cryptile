#pragma once

#include "kdf_params.h"

#include <QString>


bool deriveKey(const QString& password, const KdfParams& params, std::uint8_t* pkey, std::size_t len);