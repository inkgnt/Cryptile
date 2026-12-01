#include "vault_model.h"

#include "storage/record_fields.h"
#include "storage/tlv.h"

#include <QStringList>
#include <utility>

namespace {

QString makeText(const cryptile_record::RecordMeta& meta)
{
    QStringList lines;

    if (const auto* scheme = cryptile_tag::findScheme(meta.type))
        lines.append(QString::fromUtf8(scheme->name));

    std::vector<cryptile_record::Field> fields;
    if (cryptile_record::decodeFields(meta.nonsecret, fields) != TLV_OK) {
        lines.append("Unreadable record fields");
        return lines.join(u'\n');
    }

    for (const auto& field : fields) {
        const char* name = cryptile_tag::tagTitle(field.tag);
        if (*name == '\0')
            continue;

        lines.append(QString::fromUtf8(name) + ": " + QString::fromUtf8(field.value));
    }

    return lines.join(u'\n');
}

}


VaultModel::VaultModel(Vault* const p_vault, QObject* parent)
    : QAbstractListModel(parent)
    , m_pvault(p_vault)
{
    connect(m_pvault, &Vault::recordChanged, this, &VaultModel::onRecordChanged);
    connect(m_pvault, &Vault::recordDeleted, this, &VaultModel::onRecordDeleted);
}


int VaultModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;

    return static_cast<int>(m_entries.size());
}


QVariant VaultModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return QVariant{};

    const auto& entry = m_entries[static_cast<size_t>(index.row())];

    switch(role) {
    case Qt::DisplayRole: return entry.text;
    case Role::UuidRole: return QVariant::fromValue(entry.uuid);
    case Role::FavoriteRole: return entry.favorite;
    case Role::LastAccessedAtRole: return static_cast<qint64>(entry.last_accessed_at);
    default:
        return QVariant{};
    }
}


int VaultModel::reload()
{
    std::vector<cryptile_record::RecordMeta> records;
    const int rc = m_pvault->getAllRecordMeta(records);
    if (rc != VAULT_OK)
        return rc;

    std::vector<Entry> entries;
    entries.reserve(records.size());

    for (const cryptile_record::RecordMeta& meta : records)
        entries.emplace_back(meta);

    beginResetModel();
    m_entries = std::move(entries);
    endResetModel();

    return rc;
}


void VaultModel::onRecordChanged(const cryptile_record::RecordMeta& meta)
{
    Entry entry(meta);

    const int row = findRow(entry.uuid);
    if (row >= 0) {
        m_entries[static_cast<std::size_t>(row)] = std::move(entry);

        const QModelIndex changed = index(row);
        emit dataChanged(changed, changed);
        return;
    }

    const int last = rowCount();
    beginInsertRows(QModelIndex(), last, last);
    m_entries.push_back(std::move(entry));
    endInsertRows();
}


void VaultModel::onRecordDeleted(std::array<std::uint8_t, UUID_SIZE> uuid)
{
    const int row = findRow(uuid);
    if (row < 0)
        return;

    beginRemoveRows(QModelIndex(), row, row);
    m_entries.erase(m_entries.begin() + row);
    endRemoveRows();
}


VaultModel::Entry::Entry(const cryptile_record::RecordMeta& meta)
    : uuid(meta.uuid), last_accessed_at(meta.last_accessed_at), favorite(meta.favorite), text(makeText(meta)) {}


int VaultModel::findRow(const std::array<std::uint8_t, UUID_SIZE>& uuid) const
{
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].uuid == uuid)
            return static_cast<int>(i);
    }

    return -1;
}
