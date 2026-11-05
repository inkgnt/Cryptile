#pragma once

#include <cstdint>
#include <cstddef>

#define TLV_OK 0
#define TLV_MISUSE -1
#define TLV_CORRUPT 1

namespace cryptile_tlv {

int writeTlv(std::uint8_t* out, std::size_t& out_len,
             const std::uint8_t tag, const std::uint8_t* value, const std::uint32_t length);

int readTlv(const std::uint8_t* in, std::size_t& in_len,
            std::uint8_t& tag, std::uint8_t* value, std::uint32_t& length);

}
