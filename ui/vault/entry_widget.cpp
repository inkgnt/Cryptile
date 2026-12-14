#include "entry_widget.h"
#include "common/theme.h"
#include "ui_entry_widget.h"

#include "storage/record_fields.h"
#include "storage/tlv.h"

#include <QDateTime>
#include <QLocale>
#include <QStringList>
#include <QToolButton>


EntryWidget::EntryWidget(const cryptile_record::RecordMeta& record,
                         QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::EntryWidget)
{
    ui->setupUi(this);

    ui->favoriteButton->setCheckable(true);
    ui->favoriteButton->setIcon(QIcon(new ThemedIconEngine("star", "star_filled")));
    ui->favoriteButton->setChecked(record.favorite);

    ui->moreButton->setIcon(QIcon(new ThemedIconEngine("more")));

    setRecord(record);
}


EntryWidget::~EntryWidget()
{
    delete ui;
}


void EntryWidget::setRecord(const cryptile_record::RecordMeta& meta)
{
    QStringList lines;

    if (const auto* scheme = cryptile_tag::findScheme(meta.type))
        lines.append(QString::fromUtf8(scheme->name));

    std::vector<cryptile_record::Field> fields;
    if (cryptile_record::decodeFields(meta.nonsecret, fields) == TLV_OK) {
        for (const auto& field : fields) {
            const char* name = cryptile_tag::tagTitle(field.tag);
            if (*name == '\0')
                continue;

            lines.append(QString::fromUtf8(name) + ": " + QString::fromUtf8(field.value));
        }
    } else {
        lines.append("Unreadable record fields");
    }

    ui->fieldsLabel->setText(lines.join(u'\n'));

    const auto lastAccess = QDateTime::fromMSecsSinceEpoch(meta.last_accessed_at);
    ui->lastAccessLabel->setText(
        QString("Last accessed %1").arg(locale().toString(lastAccess, QLocale::ShortFormat))
    );

    ui->favoriteButton->setChecked(meta.favorite);
}


QString EntryWidget::searchText() const
{
    return ui->fieldsLabel->text();
}


QToolButton* EntryWidget::favoriteButton() const
{
    return ui->favoriteButton;
}


QToolButton* EntryWidget::moreButton() const
{
    return ui->moreButton;
}
