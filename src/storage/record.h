#pragma once

#include "crypto/crypto_params.h"
#include "storage/tags.h"

#include <array>
#include <cstdint>
#include <vector>

namespace cryptile_record {

struct RecordMeta {
    std::array<std::uint8_t, UUID_SIZE> uuid{};
    cryptile_tag::RecordType type{};
    std::int64_t created_at = 0;
    std::int64_t updated_at = 0;
    std::int64_t last_accessed_at = 0;
    bool favorite = false;
    std::vector<std::uint8_t> nonsecret;
};

}
