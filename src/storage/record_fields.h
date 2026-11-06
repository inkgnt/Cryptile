#pragma once

#include "storage/tags.h"

#include <QByteArray>

#include <cstdint>
#include <vector>

namespace cryptile_record {

struct Field {
    cryptile_tag::TlvTag tag;
    QByteArray value;
};


int encodeFields(const std::vector<Field>& fields, std::vector<std::uint8_t>& nonsecret, std::vector<std::uint8_t>& secret);

int decodeFields(const std::vector<std::uint8_t>& buf, std::vector<Field>& out);

QByteArray fieldValue(const std::vector<Field>& fields, cryptile_tag::TlvTag tag);

}
