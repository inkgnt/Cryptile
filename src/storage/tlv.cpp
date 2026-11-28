#include "tlv.h"

#include <cstring>

namespace cryptile_tlv {

int writeTlv(std::uint8_t* out, std::size_t& out_len,
             const std::uint8_t tag, const std::uint8_t* value, const std::uint32_t length) {

    const std::size_t need { sizeof(tag) + sizeof(length) + length };
    const std::size_t old_out_len { out_len }; out_len = need;

    if (out) {
        if (need > old_out_len)
            return TLV_MISUSE;
        *out++ = tag;
        std::memcpy(out, &length, sizeof(length)); out += sizeof(length);
        if (length)
            std::memcpy(out, value, length);
    }

    return TLV_OK;
}

int readTlv(const std::uint8_t* in, std::size_t& in_len,
            std::uint8_t& tag, std::uint8_t* value, std::uint32_t& length) {
    if (!in)
        return TLV_MISUSE;

    if (in_len < sizeof(tag) + sizeof(length))
        return TLV_CORRUPT;

    tag = *in;
    std::uint32_t old_length = length;
    std::memcpy(&length, in + sizeof(tag), sizeof(length));

    if (in_len - sizeof(tag) - sizeof(length) < length)
        return TLV_CORRUPT;

    in_len = sizeof(tag) + sizeof(length) + length;

    if (value) {
        if (length > old_length)
            return TLV_MISUSE;
        std::memcpy(value, in + sizeof(tag) + sizeof(length), length);
    }
    return TLV_OK;
}

}
