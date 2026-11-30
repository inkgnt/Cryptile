#include "vault_view.h"
#include "ui_vault_view.h"

#include "entry_widget.h"
#include "common/theme.h"
#include "entry_editor/entry_editor_view.h"

#include <QLineEdit>
#include <QToolButton>
#include <QMessageBox>
#include <QPersistentModelIndex>


namespace {
    constexpr auto uuidRole = Qt::UserRole;
    constexpr auto nonSensitiveDataRole = Qt::UserRole + 1;

    bool getItemUuid(const QListWidgetItem* item, std::array<std::uint8_t, UUID_SIZE>& uuid)
    {
        if (!item)
            return false;

        const QVariant data = item->data(uuidRole);
        if (data.metaType() != QMetaType::fromType<std::array<std::uint8_t, UUID_SIZE>>())
            return false;

        uuid = data.value<std::array<std::uint8_t, UUID_SIZE>>();
        return true;
    }
}


VaultView::VaultView(Vault* const p_vault, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::VaultView)
    , m_pvault(p_vault)
{
    ui->setupUi(this);

    QAction* action = ui->searchLine->addAction(QIcon(new ThemedIconEngine("search")), QLineEdit::LeadingPosition);
    for (QObject* object : action->associatedObjects()) {
        if (QToolButton* button = qobject_cast<QToolButton*>(object))
            button->setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    ui->addEntryButton->setIcon(QIcon(new ThemedIconEngine("add")));
    ui->deleteEntryButton->setIcon(QIcon(new ThemedIconEngine("delete")));
    ui->lockButton->setIcon(QIcon(new ThemedIconEngine("lock")));
    ui->importButton->setIcon(QIcon(new ThemedIconEngine("import")));
    ui->exportButton->setIcon(QIcon(new ThemedIconEngine("export")));
    ui->settingsButton->setIcon(QIcon(new ThemedIconEngine("settings")));

    connect(ui->searchLine, &QLineEdit::textChanged, this, &VaultView::applyFilter);
    connect(ui->addEntryButton, &QPushButton::clicked, this, &VaultView::onAddEntryButtonClicked);
    connect(ui->deleteEntryButton, &QPushButton::clicked, this, &VaultView::onDeleteEntryButtonClicked);
    connect(ui->lockButton, &QPushButton::clicked, this, &VaultView::lockRequested);
    connect(ui->importButton, &QPushButton::clicked, this, &VaultView::onImportButtonClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &VaultView::onExportButtonClicked);
    connect(ui->settingsButton, &QPushButton::clicked, this, &VaultView::onSettingsButtonClicked);

    connect(ui->listWidget, &QListWidget::itemDoubleClicked, this, &VaultView::onEntryDoubleClicked);

    loadDataToList();
}


VaultView::~VaultView()
{
    delete ui;
}


void VaultView::applyFilter(const QString &filter)
{
    for (int i = 0; i < ui->listWidget->count(); ++i) {
        QListWidgetItem* item = ui->listWidget->item(i);
        bool matches = filter.isEmpty() || item->data(nonSensitiveDataRole).toString().contains(filter, Qt::CaseInsensitive);
        item->setHidden(!matches);
    }
}


void VaultView::onAddEntryButtonClicked()
{
    showEntryEditor(new EntryEditorView(ui->stackedWidget));
}


void VaultView::onDeleteEntryButtonClicked()
{
    QListWidgetItem* selectedItem = ui->listWidget->currentItem();
    if (!selectedItem)
        return;

    std::array<std::uint8_t, UUID_SIZE> uuid{};
    if (!getItemUuid(selectedItem, uuid))
        return;

    const QString text = selectedItem->data(nonSensitiveDataRole).toString();

    auto* box = new QMessageBox(QMessageBox::Question, "Delete entry",
                                QString("Delete this entry?\n\n%1").arg(text),
                                QMessageBox::Yes | QMessageBox::No, this);
    box->setAttribute(Qt::WA_DeleteOnClose);

    const QPersistentModelIndex itemIndex(ui->listWidget->model()->index(ui->listWidget->row(selectedItem), 0));

    connect(box, &QMessageBox::finished, this, [this, box, uuid, itemIndex] {
        if (box->clickedButton() != box->button(QMessageBox::Yes))
            return;

        const int rc = m_pvault->deleteRecord(uuid);
        if (rc != VAULT_OK && rc != VAULT_NOTFOUND) {
            showMessage(this, QMessageBox::Critical, QString("Can't delete the entry (code %1)!").arg(rc));
            return;
        }

        if (itemIndex.isValid())
            delete ui->listWidget->takeItem(itemIndex.row());
        else
            loadDataToList();
    });

    box->open();
}


void VaultView::onImportButtonClicked()
{
    //
}


void VaultView::onExportButtonClicked()
{
    //
}


void VaultView::onSettingsButtonClicked()
{
    //
}


void VaultView::onEntryEditorCloseRequested()
{
    if (!m_entryEditor)
        return;

    ui->stackedWidget->setCurrentWidget(ui->pageWidget);

    ui->stackedWidget->removeWidget(m_entryEditor);
    m_entryEditor->deleteLater();
    m_entryEditor = nullptr;
}


void VaultView::onEntryEditorCreateRequested(cryptile_tag::RecordType type,
                                             std::vector<std::uint8_t> nonsecret, std::vector<std::uint8_t> secret)
{
    cryptile_record::RecordMeta meta;

    int rc = m_pvault->createRecord(type, nonsecret, secret, meta);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't save the entry (code %1)!").arg(rc));
        return;
    }

    onEntryEditorCloseRequested();
    insertEntryItem(ui->listWidget->count(), meta);
}


void VaultView::onEntryEditorUpdateRequested(std::array<std::uint8_t, UUID_SIZE> uuid, cryptile_tag::RecordType type,
                                             std::vector<std::uint8_t> nonsecret, std::vector<std::uint8_t> secret)
{
    cryptile_record::RecordMeta meta;

    int rc = m_pvault->updateRecord(uuid, type, nonsecret, secret, meta);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't update the entry (code %1)!").arg(rc));
        return;
    }

    onEntryEditorCloseRequested();

}


void VaultView::onEntryDoubleClicked(QListWidgetItem* item) {
    std::array<std::uint8_t, UUID_SIZE> uuid{};
    if (!getItemUuid(item, uuid))
        return;

    cryptile_record::RecordMeta meta;
    std::vector<std::uint8_t> secret;

    int rc = m_pvault->getRecord(uuid, meta, secret);

    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't open this record! Error code: %1").arg(rc));
        return;
    }

    showEntryEditor(new EntryEditorView(meta, secret, ui->stackedWidget));
}


void VaultView::onFavoriteChangeRequested(std::array<std::uint8_t, UUID_SIZE> uuid, bool favorite)
{
    const int rc = m_pvault->updateFavorite(uuid, favorite);
    if (rc == VAULT_OK)
        return;

    if (auto* button = qobject_cast<QToolButton*>(sender()))
        button->setChecked(!favorite);

    showMessage(this, QMessageBox::Warning, QString("Can't update favorite (code %1).").arg(rc));
}


void VaultView::insertEntryItem(int row, const cryptile_record::RecordMeta& meta)
{
    auto* item = new QListWidgetItem();
    auto* widget = new EntryWidget(meta);

    connect(widget->favoriteButton(), &QToolButton::clicked, this,
            [this, uuid = meta.uuid](bool favorite) { onFavoriteChangeRequested(uuid, favorite); });

    item->setData(uuidRole, QVariant::fromValue(meta.uuid));
    item->setData(nonSensitiveDataRole, widget->searchText());

    item->setSizeHint(widget->sizeHint());

    ui->listWidget->insertItem(row, item);
    ui->listWidget->setItemWidget(item, widget);
}


int VaultView::findEntryItemIndexByUuid(const std::array<std::uint8_t, UUID_SIZE>& uuid) const
{
    for (int i = 0; i < ui->listWidget->count(); ++i) {
        std::array<std::uint8_t, UUID_SIZE> cur;
        if (getItemUuid(ui->listWidget->item(i), cur) && cur == uuid)
            return i;
    }

    return -1;
}


void VaultView::showEntryEditor(EntryEditorView* editor) {
    m_entryEditor = editor;

    connect(m_entryEditor, &EntryEditorView::entryEditorCloseRequested, this, &VaultView::onEntryEditorCloseRequested);
    connect(m_entryEditor, &EntryEditorView::entryEditorCreateRequested, this, &VaultView::onEntryEditorCreateRequested);
    connect(m_entryEditor, &EntryEditorView::entryEditorUpdateRequested, this, &VaultView::onEntryEditorUpdateRequested);

    ui->stackedWidget->addWidget(m_entryEditor);
    ui->stackedWidget->setCurrentWidget(m_entryEditor);
}


void VaultView::loadDataToList()
{
    std::vector<cryptile_record::RecordMeta> recordsMeta;
    const int rc = m_pvault->getAllRecordMeta(recordsMeta);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Warning, QString("Can't load entries (code %1).").arg(rc));
        return;
    }

    ui->listWidget->clear();

    for (const auto& recordMeta : recordsMeta)
        insertEntryItem(ui->listWidget->count(), recordMeta);

    if (!ui->searchLine->text().isEmpty())
        applyFilter(ui->searchLine->text());
}
