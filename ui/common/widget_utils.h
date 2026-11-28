#pragma once

#include "storage/record_fields.h"
#include "storage/tags.h"
#include <QLineEdit>
#include <QMessageBox>

void addVisibilityToggle(QLineEdit* edit);

struct EditorRow {
    cryptile_tag::TlvTag tag;
    QWidget* row;
    QWidget* editor;
};

EditorRow createEditorRow(cryptile_tag::TlvTag tag, QWidget* parent);
EditorRow createEditorRow(cryptile_record::Field field, QWidget* parent);

QWidget* createEditor(cryptile_tag::TlvTag tag, QWidget* parent);

QByteArray editorValue(const QWidget* editor);
void setEditorValue(QWidget* editor, const QByteArray& value);

void setEditorReadOnly(QWidget* editor, bool readOnly);

inline void showMessage(QWidget* parent, QMessageBox::Icon icon, const QString& text) {
    auto* box = new QMessageBox(icon, "Error", text, QMessageBox::Ok, parent);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}
