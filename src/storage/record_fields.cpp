#include "record_fields.h"

#include "storage/tlv.h"

#include <cstdint>
#include <utility>

namespace {

int appendTlv(std::vector<std::uint8_t>& buf, std::uint8_t tag, const QByteArray& value)
{
    if (static_cast<std::uint64_t>(value.size()) > UINT32_MAX)
        return TLV_MISUSE;

    const auto* data = reinterpret_cast<const std::uint8_t*>(value.constData());
    const auto  len  = static_cast<std::uint32_t>(value.size());

    std::size_t need = 0;
    cryptile_tlv::writeTlv(nullptr, need, tag, data, len);

    const std::size_t pos = buf.size();
    buf.resize(pos + need);
    return cryptile_tlv::writeTlv(buf.data() + pos, need, tag, data, len);
}

}

namespace cryptile_record {

int encodeFields(const std::vector<Field>& fields, std::vector<std::uint8_t>& nonsecret, std::vector<std::uint8_t>& secret)
{
    std::vector<std::uint8_t> ns;
    std::vector<std::uint8_t> s;

    for (const auto& field : fields) {
        std::vector<std::uint8_t>& buf = cryptile_tag::isSecret(field.tag) ? s : ns;
        const int rc = appendTlv(buf, static_cast<std::uint8_t>(field.tag), field.value);
        if (rc != TLV_OK)
            return rc;
    }

    nonsecret = std::move(ns);
    secret = std::move(s);
    return TLV_OK;
}

int decodeFields(const std::vector<std::uint8_t>& buf, std::vector<Field>& out)
{
    std::vector<Field> fields;
    std::size_t pos = 0;

    while (pos < buf.size()) {
        std::size_t len = buf.size() - pos;
        std::uint8_t tag = 0;
        std::uint32_t value_len = 0;

        const int rc = cryptile_tlv::readTlv(buf.data() + pos, len, tag, nullptr, value_len);
        if (rc != TLV_OK)
            return rc;

        const auto* value = reinterpret_cast<const char*>(buf.data() + pos + len - value_len);
        fields.push_back({static_cast<cryptile_tag::TlvTag>(tag), QByteArray(value, value_len)});
        pos += len;
    }

    out = std::move(fields);
    return TLV_OK;
}

QByteArray fieldValue(const std::vector<Field>& fields, cryptile_tag::TlvTag tag)
{
    for (const auto& field : fields) {
        if (field.tag == tag)
            return field.value;
    }
    return {};
}

}
