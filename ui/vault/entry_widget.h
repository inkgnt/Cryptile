#pragma once

#include "storage/record.h"

#include <QString>
#include <QWidget>

namespace Ui {
    class EntryWidget;
}

class QToolButton;

class EntryWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EntryWidget(const cryptile_record::RecordMeta& record,
                         QWidget* parent = nullptr);
    ~EntryWidget() override;

    void setRecord(const cryptile_record::RecordMeta& record);

    QString searchText() const;

    QToolButton* favoriteButton() const;

private:
    Ui::EntryWidget* ui;
};
