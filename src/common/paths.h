#pragma once

#include <QDir>
#include <QStandardPaths>
#include <QString>

inline const char KDF_FILE_NAME[] = "cryptile_kdf_params.bin";
inline const char DB_FILE_NAME[]  = "cryptile_db.sqlite";
inline const char SETTINGS_FILE_NAME[] = "cryptile_settings.json";

inline QString dataPath(const char* fileName)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(fileName);
}
