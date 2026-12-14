#pragma once

#include "entry_editor/entry_editor_view.h"
#include "storage/vault.h"

#include <QAbstractListModel>
#include <QWidget>
#include <QStackedWidget>
#include <QListWidget>


namespace Ui {
    class VaultView;
}

class VaultView : public QWidget
{
    Q_OBJECT

public:
    explicit VaultView(Vault* const p_vault, QWidget *parent = nullptr);
    ~VaultView();

signals:
    void lockRequested();

private slots:
    void applyFilter(const QString &filter);

    void onAddEntryButtonClicked();
    void onDeleteEntryButtonClicked();
    void onImportButtonClicked();
    void onExportButtonClicked();
    void onSettingsButtonClicked();

    void onEntryEditorCloseRequested();
    void onEntryEditorCreateRequested(cryptile_tag::RecordType type,
                                      std::vector<std::uint8_t> nonsecret, std::vector<std::uint8_t> secret);

    void onEntryEditorUpdateRequested(std::array<std::uint8_t, UUID_SIZE> uuid, cryptile_tag::RecordType type,
                                      std::vector<std::uint8_t> nonsecret, std::vector<std::uint8_t> secret);
    void onEntryDoubleClicked(QListWidgetItem* item);

    void onFavoriteChangeRequested(std::array<std::uint8_t, UUID_SIZE> uuid, bool favorite);

    void onRecordChanged(const cryptile_record::RecordMeta& meta);
    void onRecordDeleted(std::array<std::uint8_t, UUID_SIZE> uuid);

private:
    Ui::VaultView *ui;

    EntryEditorView* m_entryEditor = nullptr;
    Vault* const m_pvault;

    std::unordered_map<std::array<std::uint8_t, UUID_SIZE>, QListWidgetItem*,
                       decltype([](const std::array<std::uint8_t, UUID_SIZE>& uuid){
                           std::size_t h;
                           std::memcpy(&h, uuid.data(), sizeof h);
                           return h;})>
        m_pitems{};

    void insertEntryItem(const cryptile_record::RecordMeta& meta);

    void showEntryEditor(EntryEditorView* editor);
    void showEntryMenu(const std::array<std::uint8_t, UUID_SIZE>& uuid, const QPoint& globalPos);

    void deleteEntry(const std::array<std::uint8_t, UUID_SIZE>& uuid);

    void resetList();
};
