#include "entry_editor_view.h"
#include "ui_entry_editor_view.h"

#include "common/theme.h"
#include "storage/record_fields.h"
#include "storage/tlv.h"

#include <algorithm>
#include <utility>


EntryEditorView::EntryEditorView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::EntryEditorView)
{
    using namespace cryptile_tag;

    init();

    for (const auto& scheme : schemes) {
        ui->comboBox->addItem(scheme.name);
    }

    connect(ui->comboBox, &QComboBox::currentIndexChanged, this, &EntryEditorView::comboIndexChanged);
    connect(ui->okButton, &QPushButton::clicked, this, [this](){
        std::vector<std::uint8_t> nonsecret;
        std::vector<std::uint8_t> secret;
        int rc = encodeFields(nonsecret, secret);

        if (rc != TLV_OK) {
            showMessage(this, QMessageBox::Critical, QString("Can't create entry! Error code: %1").arg(rc));
            return;
        }

        const auto type = cryptile_tag::schemes[ui->comboBox->currentIndex()].type;
        emit entryEditorCreateRequested(type, std::move(nonsecret), std::move(secret));
    });

    comboIndexChanged(0);
}


EntryEditorView::EntryEditorView(const std::array<std::uint8_t, UUID_SIZE>& uuid,
                                 const cryptile_record::RecordMeta& meta, const std::vector<std::uint8_t>& secret,
                                 QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::EntryEditorView)
{
    init();
    setFixedType(meta.type);

    if (!loadFields(meta, secret, false)) {
        ui->okButton->hide();
        ui->addCustomFieldButton->hide();
        return;
    }


    connect(ui->okButton, &QPushButton::clicked, this, [this, uuid, type = meta.type](){
        std::vector<std::uint8_t> nonsecret;
        std::vector<std::uint8_t> secret;
        int rc = encodeFields(nonsecret, secret);

        if (rc != TLV_OK) {
            showMessage(this, QMessageBox::Critical, QString("Can't update entry! Error code: %1").arg(rc));
            return;
        }

        emit entryEditorUpdateRequested(uuid, type, std::move(nonsecret), std::move(secret));
    });
}

int EntryEditorView::encodeFields(std::vector<std::uint8_t>& nonsecret, std::vector<std::uint8_t>& secret) {

    std::vector<cryptile_record::Field> fields;
    fields.reserve(m_editorRows.size());
    for (auto& editorRow : m_editorRows) {
        fields.push_back({editorRow.tag, editorValue(editorRow.editor)});

        if (editorRow.tag == cryptile_tag::TlvTag::card_number)
            fields.push_back({cryptile_tag::TlvTag::last_four_digits, editorValue(editorRow.editor).right(4)});
    }

    return cryptile_record::encodeFields(fields, nonsecret, secret);
}

EntryEditorView::EntryEditorView(const cryptile_record::RecordMeta& meta, const std::vector<std::uint8_t>& secret,
                                 QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::EntryEditorView)
{
    init();
    setFixedType(meta.type);

    ui->okButton->hide();
    ui->addCustomFieldButton->hide();

    loadFields(meta, secret, true);
}


EntryEditorView::~EntryEditorView()
{
    clear();
    delete ui;
}


void EntryEditorView::init()
{
    ui->setupUi(this);

    ui->backButton->setIcon(QIcon(new ThemedIconEngine("arrow_back")));
    ui->backButton->setShortcut(QKeySequence(Qt::Key_Escape));

    connect(ui->backButton, &QPushButton::clicked, this, &EntryEditorView::entryEditorCloseRequested);
}

void EntryEditorView::setFixedType(cryptile_tag::RecordType type)
{
    if (const cryptile_tag::RecordScheme* scheme = cryptile_tag::findScheme(type))
        ui->comboBox->addItem(scheme->name);
    ui->comboBox->setDisabled(true);
}

bool EntryEditorView::loadFields(const cryptile_record::RecordMeta& meta, const std::vector<std::uint8_t>& secret,
                                 bool readOnly) {

    std::vector<cryptile_record::Field> fields;
    int rc = cryptile_record::decodeFields(meta.nonsecret, fields);

    if (rc != TLV_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't decode nonsecret fields of the entry! Error: %1").arg(rc));
        return false;
    }

    std::vector<cryptile_record::Field> secret_fields;

    rc = cryptile_record::decodeFields(secret, secret_fields);

    if (rc != TLV_OK) {
        showMessage(this, QMessageBox::Critical, QString("Can't decode secret fields of the entry! Error: %1").arg(rc));
        return false;
    }

    fields.insert(fields.end(), secret_fields.begin(), secret_fields.end());

    const cryptile_tag::RecordScheme* scheme = cryptile_tag::findScheme(meta.type);
    if (!scheme)
        return false;

    for (cryptile_tag::TlvTag tag : scheme->tags) {
        const auto it = std::find_if(fields.begin(), fields.end(),
                                     [tag](const cryptile_record::Field& field) { return field.tag == tag; });

        const auto editorRow = createEditorRow(tag, ui->scrollAreaWidgetContents);
        ui->verticalLayout->insertWidget(ui->verticalLayout->count() - 1, editorRow.row);
        if (it != fields.end())
            setEditorValue(editorRow.editor, it->value);
        setEditorReadOnly(editorRow.editor, readOnly);
        m_editorRows.append(editorRow);
    }

    return true;
}


void EntryEditorView::comboIndexChanged(int index)
{
    if (index < 0 || index >= static_cast<int>(cryptile_tag::SCHEMES_COUNT))
        return;

    clear();

    for (cryptile_tag::TlvTag tag : cryptile_tag::schemes[index].tags) {
        const auto editorRow = createEditorRow(tag, ui->scrollAreaWidgetContents);
        ui->verticalLayout->insertWidget(ui->verticalLayout->count() - 1, editorRow.row);
        m_editorRows.append(editorRow);
    }
}

void EntryEditorView::clear()
{
    for (auto& editorRow : m_editorRows)
        editorRow.row->deleteLater();
    m_editorRows.clear();
}
