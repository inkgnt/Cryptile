#include "entry_editor_view.h"
#include "ui_entry_editor_view.h"

#include "common/theme.h"

#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace {

QString tagTitle(data_record::TlvTag tag)
{
    using data_record::TlvTag;

    switch (tag) {
        case TlvTag::title:                return "Title";
        case TlvTag::favorite:             return "Favorite";
        case TlvTag::url:                  return "URL";
        case TlvTag::last_four_digits:     return "Last four digits";
        case TlvTag::billing_address_uuid: return {};
        case TlvTag::login:                return "Login";
        case TlvTag::password:             return "Password";
        case TlvTag::notes:                return "Notes";
        case TlvTag::card_number:          return "Card number";
        case TlvTag::expiration:           return "Expiration date";
        case TlvTag::cvv:                  return "CVV";
        case TlvTag::cardholder_name:      return "Cardholder name";
        case TlvTag::full_name:            return "Full name";
        case TlvTag::country:              return "Country";
        case TlvTag::city:                 return "City";
        case TlvTag::address_line1:        return "Address line 1";
        case TlvTag::address_line2:        return "Address line 2";
        case TlvTag::state:                return "State";
        case TlvTag::zip:                  return "ZIP code";
        case TlvTag::phone:                return "Phone";
        case TlvTag::extended_nonsecret:
        case TlvTag::extended_secret:      return {};
    }
    return {};
}

QWidget *createEditor(data_record::TlvTag tag, QWidget *parent)
{
    using data_record::TlvTag;

    switch (tag) {
        case TlvTag::notes: {
            auto *edit = new QPlainTextEdit(parent);
            edit->setTabChangesFocus(true);
            edit->setFixedHeight(150);
            return edit;
        }
        case TlvTag::password:
        case TlvTag::cvv: {
            auto *edit = new QLineEdit(parent);
            edit->setEchoMode(QLineEdit::Password);
            return edit;
        }
        case TlvTag::card_number:
    default:
        return new QLineEdit(parent);
    }
}

}


EntryEditorView::EntryEditorView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::EntryEditorView)
{
    using namespace::data_record;

    ui->setupUi(this);

    ui->backButton->setIcon(QIcon(new ThemedIconEngine("arrow_back")));
    connect(ui->backButton, &QPushButton::clicked, this, &EntryEditorView::closeRequested);


    for (const auto& scheme : schemes) {
        ui->comboBox->addItem(scheme.name);
    }

    connect(ui->comboBox, &QComboBox::currentIndexChanged, this, &EntryEditorView::comboIndexChanged);

    comboIndexChanged(0);
}

EntryEditorView::~EntryEditorView()
{
    delete ui;
}


void EntryEditorView::comboIndexChanged(int index)
{
    clearFields();

    for (data_record::TlvTag tag : data_record::schemes[index].tags)
        addField(tag);
}

void EntryEditorView::onAccepted()
{

}

void EntryEditorView::addField(data_record::TlvTag tag)
{
    auto *row = new QWidget(ui->scrollAreaWidgetContents);
    auto *layout = new QVBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new QLabel(tagTitle(tag), row));

    QWidget *editor = createEditor(tag, row);

    layout->addWidget(editor);

    ui->verticalLayout->insertWidget(ui->verticalLayout->count() - 1, row);
    m_fields.append({tag, row, editor});
}

void EntryEditorView::clearFields()
{
    for (Field& field : m_fields)
        delete field.row;
    m_fields.clear();
}