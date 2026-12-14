#include "vault_view.h"
#include "ui_vault_view.h"

#include "entry_widget.h"
#include "common/theme.h"
#include "entry_editor/entry_editor_view.h"

#include <QLineEdit>
#include <QToolButton>
#include <QMessageBox>
#include <QMenu>

namespace {

    enum Roles : int {
        UuidRole = Qt::UserRole + 1,
        LastAccessedAtRole,
        NonSecretRole,
        FavoriteRole
    };


    bool getItemUuid(const QListWidgetItem* item, std::array<std::uint8_t, UUID_SIZE>& uuid)
    {
        if (!item)
            return false;

        const QVariant data = item->data(Roles::UuidRole);
        if (data.metaType() != QMetaType::fromType<std::array<std::uint8_t, UUID_SIZE>>())
            return false;

        uuid = data.value<std::array<std::uint8_t, UUID_SIZE>>();
        return true;
    }


    void setRoles(QListWidgetItem* item, EntryWidget* widget, const cryptile_record::RecordMeta& meta)
    {
        item->setData(Roles::UuidRole, QVariant::fromValue(meta.uuid));
        item->setData(Roles::LastAccessedAtRole, static_cast<qint64>(meta.last_accessed_at));
        item->setData(Roles::NonSecretRole, widget->searchText());
        item->setData(Roles::FavoriteRole, meta.favorite);
    }

    class EntryItem final : public QListWidgetItem {
    public:
        bool operator <(const QListWidgetItem& other) const override {
            bool favorite = data(Roles::FavoriteRole).toBool();
            bool other_favorite = other.data(Roles::FavoriteRole).toBool();

            if (favorite != other_favorite)
                return favorite;

            qint64 last_accessed_at = data(Roles::LastAccessedAtRole).toLongLong();
            qint64 other_last_accessed_at = other.data(Roles::LastAccessedAtRole).toLongLong();

            if (last_accessed_at != other_last_accessed_at)
                return last_accessed_at > other_last_accessed_at;

            return data(Roles::UuidRole).value<std::array<std::uint8_t, UUID_SIZE>>() <
                   other.data(Roles::UuidRole).value<std::array<std::uint8_t, UUID_SIZE>>();
        }
    };
}


VaultView::VaultView(Vault* const p_vault, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::VaultView)
    , m_pvault(p_vault)
{
    ui->setupUi(this);
    ui->listWidget->setSortingEnabled(true);
    ui->listWidget->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(ui->listWidget, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        std::array<std::uint8_t, UUID_SIZE> uuid{};
        if (getItemUuid(ui->listWidget->itemAt(pos), uuid))
            showEntryMenu(uuid, ui->listWidget->viewport()->mapToGlobal(pos));
    });

    QAction* action = ui->searchLine->addAction(QIcon(new ThemedIconEngine("search")), QLineEdit::LeadingPosition);
    for (auto* object : action->associatedObjects()) {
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

    connect(m_pvault, &Vault::recordChanged, this, &VaultView::onRecordChanged);
    connect(m_pvault, &Vault::recordDeleted, this, &VaultView::onRecordDeleted);

    resetList();
}


VaultView::~VaultView()
{
    delete ui;
}


void VaultView::applyFilter(const QString &filter)
{
    for (int i = 0; i < ui->listWidget->count(); ++i) {
        auto* item = ui->listWidget->item(i);
        bool matches = filter.isEmpty() || item->data(Roles::NonSecretRole).toString().contains(filter, Qt::CaseInsensitive);
        item->setHidden(!matches);
    }
}


void VaultView::onAddEntryButtonClicked()
{
    showEntryEditor(new EntryEditorView(ui->stackedWidget));
}


void VaultView::onDeleteEntryButtonClicked()
{
    std::array<std::uint8_t, UUID_SIZE> uuid{};
    if (getItemUuid(ui->listWidget->currentItem(), uuid))
        deleteEntry(uuid);
}


void VaultView::deleteEntry(const std::array<std::uint8_t, UUID_SIZE>& uuid)
{
    const auto it = m_pitems.find(uuid);
    if (it == m_pitems.end())
        return;

    const QString text = it->second->data(Roles::NonSecretRole).toString();

    auto* box = new QMessageBox(QMessageBox::Question, "Delete entry",
                                QString("Delete this entry?\n\n%1").arg(text),
                                QMessageBox::Yes | QMessageBox::No, this);
    box->setAttribute(Qt::WA_DeleteOnClose);

    connect(box, &QMessageBox::finished, this, [this, box, uuid] {
        if (box->clickedButton() != box->button(QMessageBox::Yes))
            return;

        const int rc = m_pvault->deleteRecord(uuid);
        if (rc != VAULT_OK && rc != VAULT_NOTFOUND) {
            showMessage(this, QMessageBox::Critical, QString("Can't delete the entry (code %1)!").arg(rc));
            return;
        }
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
    int rc = m_pvault->createRecord(type, nonsecret, secret);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't save the entry (code %1)!").arg(rc));
        return;
    }

    onEntryEditorCloseRequested();
}


void VaultView::onEntryEditorUpdateRequested(std::array<std::uint8_t, UUID_SIZE> uuid, cryptile_tag::RecordType type,
                                             std::vector<std::uint8_t> nonsecret, std::vector<std::uint8_t> secret)
{
    int rc = m_pvault->updateRecord(uuid, type, nonsecret, secret);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't update the entry (code %1)!").arg(rc));
        return;
    }

    onEntryEditorCloseRequested();
}


void VaultView::onEntryDoubleClicked(QListWidgetItem* item)
{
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


void VaultView::onRecordChanged(const cryptile_record::RecordMeta& meta)
{
    const auto it = m_pitems.find(meta.uuid);
    if (it == m_pitems.end()) {
        insertEntryItem(meta);
        applyFilter(ui->searchLine->text());
        return;
    }

    auto* item = it->second;
    auto* widget = qobject_cast<EntryWidget*>(ui->listWidget->itemWidget(item));
    Q_ASSERT(widget);

    widget->setRecord(meta);
    setRoles(item, widget, meta);
    item->setSizeHint(widget->sizeHint());

    applyFilter(ui->searchLine->text());
}


void VaultView::onRecordDeleted(std::array<std::uint8_t, UUID_SIZE> uuid)
{
    const auto it = m_pitems.find(uuid);
    if (it == m_pitems.end())
        return;

    delete it->second;
    m_pitems.erase(it);
}


void VaultView::insertEntryItem(const cryptile_record::RecordMeta& meta)
{
    auto* item = new EntryItem();
    auto* widget = new EntryWidget(meta);

    connect(widget->favoriteButton(), &QToolButton::clicked, this,
            [this, uuid = meta.uuid](bool favorite) { onFavoriteChangeRequested(uuid, favorite); });

    QToolButton* ellipsis = widget->ellipsisButton();
    connect(ellipsis, &QToolButton::clicked, this, [this, ellipsis, uuid = meta.uuid] {
        showEntryMenu(uuid, ellipsis->mapToGlobal(QPoint(0, ellipsis->height())));
    });

    setRoles(item, widget, meta);

    ui->listWidget->addItem(item);
    ui->listWidget->setItemWidget(item, widget);

    item->setSizeHint(widget->sizeHint());

    const bool inserted = m_pitems.emplace(meta.uuid, item).second;
    Q_ASSERT(inserted);
}


void VaultView::showEntryEditor(EntryEditorView* editor) {
    m_entryEditor = editor;

    connect(m_entryEditor, &EntryEditorView::entryEditorCloseRequested, this, &VaultView::onEntryEditorCloseRequested);
    connect(m_entryEditor, &EntryEditorView::entryEditorCreateRequested, this, &VaultView::onEntryEditorCreateRequested);
    connect(m_entryEditor, &EntryEditorView::entryEditorUpdateRequested, this, &VaultView::onEntryEditorUpdateRequested);

    ui->stackedWidget->addWidget(m_entryEditor);
    ui->stackedWidget->setCurrentWidget(m_entryEditor);
}


void VaultView::showEntryMenu(const std::array<std::uint8_t, UUID_SIZE>& uuid, const QPoint& globalPos)
{
    const auto it = m_pitems.find(uuid);
    if (it == m_pitems.end())
        return;

    QMenu menu(this);
    menu.setProperty("roundedMenu", true);
    menu.setWindowFlags(menu.windowFlags() | Qt::FramelessWindowHint);
    menu.setAttribute(Qt::WA_TranslucentBackground);

    QAction* edit = menu.addAction("Edit");
    QAction* remove = menu.addAction("Delete");

    QAction* chosen = menu.exec(globalPos);

    if (!chosen)
        return;

    if (chosen == edit) {
        cryptile_record::RecordMeta meta{};
        std::vector<std::uint8_t> secret{};

        const int rc = m_pvault->getRecord(uuid, meta, secret);
        if (rc != VAULT_OK) {
            showMessage(this, QMessageBox::Warning, QString("Can't load entry (code %1).").arg(rc));
            return;
        }

        showEntryEditor(new EntryEditorView(uuid, meta, secret, ui->stackedWidget));
    }
    else if (chosen == remove)
        deleteEntry(uuid);
}


void VaultView::resetList()
{
    ui->listWidget->clear();
    m_pitems.clear();

    std::vector<cryptile_record::RecordMeta> recordsMeta;
    const int rc = m_pvault->getAllRecordMeta(recordsMeta);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Warning, QString("Can't load entries (code %1).").arg(rc));
        return;
    }

    for (const auto& recordMeta : recordsMeta)
        insertEntryItem(recordMeta);
}
