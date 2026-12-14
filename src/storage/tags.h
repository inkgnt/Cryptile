#pragma once

#include <cstdint>
#include <span>


inline constexpr std::uint8_t secretBit = 0x80;


namespace cryptile_tag {


enum class TlvTag : std::uint8_t {
    //nonsecret
    title = 0x00,
    url = 0x01,
    last_four_digits = 0x02,
    billing_address_uuid = 0x03,

    //nonsecret custom field
    extended_nonsecret = 0x7F,

    //secret
    login = 0x40 | secretBit,
    password = 0x41 | secretBit,
    notes = 0x42 | secretBit,
    card_number = 0x43 | secretBit,
    expiration = 0x44 | secretBit,
    cvv = 0x45 | secretBit,
    cardholder_name = 0x46 | secretBit,
    full_name = 0x47 | secretBit,
    country = 0x48 | secretBit,
    city = 0x49 | secretBit,
    address_line1 = 0x4A | secretBit,
    address_line2 = 0x4B | secretBit,
    state = 0x4C | secretBit,
    zip = 0x4D | secretBit,
    phone = 0x4E | secretBit,

    //secret custom field
    extended_secret = 0x7F | secretBit,
};


inline constexpr bool isSecret(TlvTag tag) {
    return (static_cast<std::uint8_t>(tag) & secretBit) != 0;
}


//only user input
inline constexpr TlvTag credentialsTags[] = {
    TlvTag::title,
    TlvTag::url,
    TlvTag::login,
    TlvTag::password,
    TlvTag::notes,
};


inline constexpr TlvTag bankCardTags[] = {
    TlvTag::title,
    TlvTag::card_number,
    TlvTag::expiration,
    TlvTag::cvv,
    TlvTag::cardholder_name,
};


inline constexpr TlvTag billingAddressTags[] = {
    TlvTag::title,
    TlvTag::full_name,
    TlvTag::country,
    TlvTag::city,
    TlvTag::address_line1,
    TlvTag::address_line2,
    TlvTag::state,
    TlvTag::zip,
    TlvTag::phone,
};


enum class RecordType : std::uint8_t {
    Credentials = 0x00,
    BankCard = 0x01,
    BillingAddress = 0x02
};


struct RecordScheme {
    RecordType type;
    const char *name;
    std::span<const TlvTag> tags;
};


inline constexpr RecordScheme schemes[] = {
    {RecordType::Credentials,    "Credentials",     credentialsTags},
    {RecordType::BankCard,       "Bank Card",       bankCardTags},
    {RecordType::BillingAddress, "Billing Address", billingAddressTags},
};


inline constexpr auto SCHEMES_COUNT = std::size(schemes);


inline constexpr const RecordScheme* findScheme(RecordType type) {
    for (const RecordScheme& scheme : schemes) {
        if (scheme.type == type)
            return &scheme;
    }
    return nullptr;
}


inline constexpr const RecordScheme* findScheme(int type) {
    for (const RecordScheme& scheme : schemes) {
        if (static_cast<int>(scheme.type) == type)
            return &scheme;
    }
    return nullptr;
}


inline constexpr const char* tagTitle(TlvTag tag)
{
    switch (tag) {
    case TlvTag::title:                return "Title"; break;
    case TlvTag::url:                  return "URL"; break;
    case TlvTag::login:                return "Login"; break;
    case TlvTag::password:             return "Password"; break;
    case TlvTag::notes:                return "Notes"; break;
    case TlvTag::card_number:          return "Card number"; break;
    case TlvTag::last_four_digits:     return "Last four digits"; break;
    case TlvTag::expiration:           return "Expiration date"; break;
    case TlvTag::cvv:                  return "CVV"; break;
    case TlvTag::cardholder_name:      return "Cardholder name"; break;
    case TlvTag::full_name:            return "Full name"; break;
    case TlvTag::country:              return "Country"; break;
    case TlvTag::city:                 return "City"; break;
    case TlvTag::address_line1:        return "Address line 1"; break;
    case TlvTag::address_line2:        return "Address line 2"; break;
    case TlvTag::state:                return "State"; break;
    case TlvTag::zip:                  return "ZIP code"; break;
    case TlvTag::phone:                return "Phone"; break;
    default:
        return "";
    }
}


}
