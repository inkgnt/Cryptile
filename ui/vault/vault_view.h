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

private:
    Ui::VaultView *ui;

    EntryEditorView* m_entryEditor = nullptr;
    Vault* const m_pvault;

    void insertEntryItem(int row, const cryptile_record::RecordMeta& meta);
    int findEntryItemIndexByUuid(const std::array<std::uint8_t, UUID_SIZE>& uuid) const;
    void showEntryEditor(EntryEditorView* editor);

    void loadDataToList();
};
