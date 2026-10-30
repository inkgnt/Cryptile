#pragma once

#include "storage/data_record.h"

#include <QList>
#include <QWidget>

namespace Ui {
    class EntryEditorView;
}

class EntryEditorView : public QWidget
{
    Q_OBJECT

public:
    explicit EntryEditorView(QWidget *parent = nullptr);
    ~EntryEditorView();

signals:
    void closeRequested();

private slots:
    void comboIndexChanged(int index);
    void onAccepted();

private:
    struct Field {
        data_record::TlvTag tag;
        QWidget* row;
        QWidget* editor;
    };

    Ui::EntryEditorView *ui;

    void clearFields();
    void addField(data_record::TlvTag tag);
    QList<Field> m_fields;
};

