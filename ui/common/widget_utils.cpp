#include "widget_utils.h"
#include "common/theme.h"

#include <QToolButton>
#include <QWidgetAction>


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
