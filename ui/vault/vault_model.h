#pragma once

#include "storage/record.h"
#include "storage/vault.h"

#include <QAbstractListModel>
#include <QString>

#include <array>
#include <cstdint>
#include <vector>

class VaultModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        UuidRole = Qt::UserRole + 1,
        LastAccessedAtRole,
        FavoriteRole
    };

    explicit VaultModel(Vault* const p_vault, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;

    int reload();

private slots:
    void onRecordChanged(const cryptile_record::RecordMeta& meta);
    void onRecordDeleted(std::array<std::uint8_t, UUID_SIZE> uuid);

private:
    struct Entry {
        std::array<std::uint8_t, UUID_SIZE> uuid{};
        std::int64_t last_accessed_at = 0;
        bool favorite = false;
        QString text;

        explicit Entry(const cryptile_record::RecordMeta& meta);
    };

    Vault* const m_pvault;
    std::vector<Entry> m_entries;

    int findRow(const std::array<std::uint8_t, UUID_SIZE>& uuid) const;
};
