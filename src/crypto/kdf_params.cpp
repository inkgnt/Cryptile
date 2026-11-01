#include "kdf_params.h"

#include <QFile>
#include <openssl/rand.h>
#include <sodium.h>

bool newKdfParams(KdfParams& params)
{
    params.ops_limit = crypto_pwhash_OPSLIMIT_SENSITIVE;
    params.mem_limit = crypto_pwhash_MEMLIMIT_SENSITIVE;
    return RAND_bytes(params.salt, sizeof params.salt) == 1;
}

bool saveKdfParams(const QString& path, const KdfParams& params)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;

    const bool written = file.write(reinterpret_cast<const char*>(&params), sizeof params) == qint64(sizeof params);
    return written && file.flush();
}

bool loadKdfParams(const QString& path, KdfParams& params)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    return file.read(reinterpret_cast<char*>(&params), sizeof params) == qint64(sizeof params);
}