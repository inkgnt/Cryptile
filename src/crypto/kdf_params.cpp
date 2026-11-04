#include "kdf_params.h"

#include <QFile>
#include <openssl/rand.h>

namespace {

constexpr std::uint32_t ARGON2_OPS_LIMIT = 4;
constexpr std::uint32_t ARGON2_MEM_LIMIT = 1024 * 1024;
constexpr std::uint32_t ARGON2_LANES     = 4;

}

namespace cryptile_kdf_params {

bool newKdfParams(KdfParams& params)
{
    params.ops_limit = ARGON2_OPS_LIMIT;
    params.mem_limit = ARGON2_MEM_LIMIT;
    params.lanes     = ARGON2_LANES;
    return RAND_bytes(params.salt, sizeof params.salt) == 1;
}


bool saveKdfParams(const QString& path, const KdfParams& params)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;

    const bool written = file.write(reinterpret_cast<const char*>(&params), sizeof params) == static_cast<qint64>(sizeof params);
    return written && file.flush();
}


bool loadKdfParams(const QString& path, KdfParams& params)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    return file.read(reinterpret_cast<char*>(&params), sizeof params) == static_cast<qint64>(sizeof params)
           && params.lanes >= 1;
}

}
