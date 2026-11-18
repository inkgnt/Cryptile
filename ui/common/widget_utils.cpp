#include "widget_utils.h"
#include "common/theme.h"

#include <QToolButton>
#include <QWidgetAction>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QLabel>
#include <QVBoxLayout>

void addVisibilityToggle(QLineEdit* edit)
{
    auto* button = new QToolButton;
    button->setCursor(Qt::ArrowCursor);
    button->setCheckable(true);
    button->setIcon(QIcon(new ThemedIconEngine("show", "hide")));

    auto* action = new QWidgetAction(edit);
    action->setDefaultWidget(button);
    edit->addAction(action, QLineEdit::TrailingPosition);

    QObject::connect(button, &QToolButton::toggled, edit, [edit](bool visible) {
        edit->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
    });
}

QWidget* createEditor(cryptile_tag::TlvTag tag, QWidget* parent)
{
    using cryptile_tag::TlvTag;

    switch (tag) {
    case TlvTag::notes: {
        auto* edit = new QPlainTextEdit(parent);
        edit->setTabChangesFocus(true);
        edit->setFixedHeight(150);
        return edit;
    }
    case TlvTag::password:
    case TlvTag::cvv: {
        auto* edit = new QLineEdit(parent);
        edit->setEchoMode(QLineEdit::Password);
        addVisibilityToggle(edit);
        return edit;
    }
    default:
        return new QLineEdit(parent);
    }
}

EditorRow createEditorRow(cryptile_tag::TlvTag tag, QWidget* parent)
{
    auto* row = new QWidget(parent);
    auto* layout = new QVBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new QLabel(cryptile_tag::tagTitle(tag), row));

    QWidget* editor = createEditor(tag, row);
    layout->addWidget(editor);
    return {tag, row, editor};
}

EditorRow createEditorRow(cryptile_record::Field field, QWidget* parent)
{
    auto* row = new QWidget(parent);
    auto* layout = new QVBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new QLabel(cryptile_tag::tagTitle(field.tag), row));

    QWidget* editor = createEditor(field.tag, row);
    setEditorValue(parent, field.value);
    layout->addWidget(editor);
    return {field.tag, row, editor};
}


QByteArray editorValue(const QWidget* editor)
{
    if (const auto* e = qobject_cast<const QLineEdit*>(editor))
        return e->text().toUtf8();
    if (const auto* e = qobject_cast<const QPlainTextEdit*>(editor))
        return e->toPlainText().toUtf8();
    return {};
}

void setEditorValue(QWidget* editor, const QByteArray& value)
{
    if (auto* e = qobject_cast<QLineEdit*>(editor))
        e->setText(QString::fromUtf8(value));
    else if (auto* e = qobject_cast<QPlainTextEdit*>(editor))
        e->setPlainText(QString::fromUtf8(value));
}

void setEditorReadOnly(QWidget* editor, bool readOnly)
{
    if (auto* e = qobject_cast<QLineEdit*>(editor))
        e->setReadOnly(readOnly);
    else if (auto* e = qobject_cast<QPlainTextEdit*>(editor))
        e->setReadOnly(readOnly);
}
