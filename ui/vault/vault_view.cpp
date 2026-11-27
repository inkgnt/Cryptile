#include "vault_view.h"
#include "storage/tlv.h"
#include "ui_vault_view.h"

#include "entry_widget.h"
#include "common/theme.h"
#include "entry_editor/entry_editor_view.h"

#include <QLineEdit>
#include <QToolButton>
#include <QMessageBox>


namespace {
    constexpr auto uuidRole = Qt::UserRole;
    constexpr auto nonSensitiveDataRole = Qt::UserRole + 1;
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

    connect(ui->listWidget, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item){

        const QVariant data = item->data(uuidRole);
        if (data.metaType() != QMetaType::fromType<std::array<std::uint8_t, UUID_SIZE>>())
            return;

        const std::array<std::uint8_t, UUID_SIZE> uuid = data.value<std::array<std::uint8_t, UUID_SIZE>>();

        cryptile_record::RecordMeta meta;
        std::vector<std::uint8_t> secret;

        int rc = m_pvault->openRecord(uuid, meta, secret);

        if (rc != TLV_OK)
            showMessage(this, QMessageBox::Critical, QString("Can't open this record! Error code: %1").arg(rc));

        m_entryEditor = new class EntryEditorView(meta, secret, this);
        connect(m_entryEditor, &EntryEditorView::entryEditorCloseRequested, this, &VaultView::onEntryEditorCloseRequested);

        ui->stackedWidget->addWidget(m_entryEditor);
        ui->stackedWidget->setCurrentWidget(m_entryEditor);
    });

    loadDataToList();
}

VaultView::~VaultView()
{
    delete ui;
}

void VaultView::onAddEntryButtonClicked()
{
    m_entryEditor = new class EntryEditorView(ui->stackedWidget);

    connect(m_entryEditor, &EntryEditorView::entryEditorCloseRequested, this, &VaultView::onEntryEditorCloseRequested);
    connect(m_entryEditor, &EntryEditorView::entryEditorCreateRequested, this, &VaultView::onEntryEditorCreateRequested);

    ui->stackedWidget->addWidget(m_entryEditor);
    ui->stackedWidget->setCurrentWidget(m_entryEditor);
}
/*
void VaultView::onDeleteEntryButtonClicked()
{
    QListWidgetItem *selectedItem = ui->listWidget->currentItem();
    if (!selectedItem || !selectedItem->isSelected())
        return;

    const QVariant data = selectedItem->data(uuidRole);
    if (data.metaType() != QMetaType::fromType<std::array<std::uint8_t, UUID_SIZE>>())
        return;

    const QString text = selectedItem->data(nonSensitiveDataRole).toString();
    if (QMessageBox::question(this, "Delete entry", QString("Delete this entry?\n\n%1").arg(text)) != QMessageBox::Yes)
        return;

    const std::array<std::uint8_t, UUID_SIZE> uuid = data.value<std::array<std::uint8_t, UUID_SIZE>>();
    int rc = m_pvault->deleteRecord(uuid);

    if (rc != VAULT_OK && rc != VAULT_NOTFOUND) {
        QMessageBox::critical(this, "Error", QString("Can't delete the entry (code %1)!").arg(rc));
        return;
    }

    delete selectedItem;
}*/


void VaultView::onDeleteEntryButtonClicked()
{
    QListWidgetItem *selectedItem = ui->listWidget->currentItem();
    if (!selectedItem)
        return;

    const QVariant data = selectedItem->data(uuidRole);
    if (data.metaType() != QMetaType::fromType<std::array<std::uint8_t, UUID_SIZE>>())
        return;

    const std::array<std::uint8_t, UUID_SIZE> uuid = data.value<std::array<std::uint8_t, UUID_SIZE>>();
    const QString text = selectedItem->data(nonSensitiveDataRole).toString();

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
    int rc = m_pvault->createRecord(type, nonsecret, secret);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't save the entry (code %1)!").arg(rc));
        return;
    }

    onEntryEditorCloseRequested();
    loadDataToList();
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
    loadDataToList();
}

void VaultView::loadDataToList()
{
    std::vector<cryptile_record::RecordMeta> records;
    const int rc = m_pvault->listRecords(records);
    if (rc != VAULT_OK) {
        showMessage(this, QMessageBox::Warning, QString("Can't load entries (code %1).").arg(rc));
        return;
    }

    ui->listWidget->clear();

    for (const auto& record : records) {

        auto* item = new QListWidgetItem(ui->listWidget);
        auto* widget = new EntryWidget(record);

        connect(widget->favoriteButton(), &QToolButton::clicked, this,
                [this, uuid = record.uuid](bool favorite) {
                    onFavoriteChangeRequested(uuid, favorite);
        });

        item->setData(uuidRole, QVariant::fromValue(record.uuid));
        item->setData(nonSensitiveDataRole, widget->searchText());

        item->setSizeHint(widget->sizeHint());

        ui->listWidget->setItemWidget(item, widget);
    }

    if (!ui->searchLine->text().isEmpty())
        applyFilter(ui->searchLine->text());
}

void VaultView::applyFilter(const QString &filter)
{
    for (int i = 0; i < ui->listWidget->count(); ++i) {
        QListWidgetItem* item = ui->listWidget->item(i);
        bool matches = filter.isEmpty() || item->data(nonSensitiveDataRole).toString().contains(filter, Qt::CaseInsensitive);
        item->setHidden(!matches);
    }
}

void VaultView::onFavoriteChangeRequested(std::array<std::uint8_t, UUID_SIZE> uuid, bool favorite)
{
    const int rc = m_pvault->setFavorite(uuid, favorite);
    if (rc == VAULT_OK)
        return;

    if (auto* button = qobject_cast<QToolButton*>(sender()))
        button->setChecked(!favorite);

    showMessage(this, QMessageBox::Warning, QString("Can't update favorite (code %1).").arg(rc));
}
