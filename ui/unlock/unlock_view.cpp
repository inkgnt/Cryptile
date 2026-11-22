#include "unlock_view.h"
#include "ui_unlock_view.h"

#include "common/widget_utils.h"

#include <QMessageBox>


UnlockView::UnlockView(Vault* const p_vault, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::UnlockView)
    , m_pvault(p_vault)
{
    if (!m_pvault)
        qFatal("UnlockView: vault is null");

    ui->setupUi(this);

    ui->passwordLineEdit->setEchoMode(QLineEdit::Password);

    addVisibilityToggle(ui->passwordLineEdit);

    connect(ui->unlockButton, &QPushButton::clicked, this, &UnlockView::onUnlockButtonClicked);
    connect(ui->passwordLineEdit, &QLineEdit::returnPressed, this, &UnlockView::onUnlockButtonClicked);
}

UnlockView::~UnlockView()
{
    delete ui;
}

void UnlockView::onUnlockButtonClicked()
{
    QString password = ui->passwordLineEdit->text();
    if (password.isEmpty())
    {
        QMessageBox::warning(this, "Error", "Password cannot be empty!");
        return;
    }

    int rc = m_pvault->unlock(password);
    ui->passwordLineEdit->clear();

    switch (rc) {
    case VAULT_OK:
        emit unlockSuccess();
        break;
    case VAULT_WRONG_KEY:
        QMessageBox::warning(this, "Error", "Wrong password!");
        break;
    case VAULT_IO:
        QMessageBox::critical(this, "Error", "Can't read the vault files!");
        break;
    case VAULT_CRYPTO:
        QMessageBox::critical(this, "Error", "Can't derive the key! Not enough memory?");
        break;
    case VAULT_DB:
        QMessageBox::critical(this, "Error", "Can't open the database!");
        break;
    default:
        QMessageBox::critical(this, "Error", QString("Unexpected error (code %1)!").arg(rc));
        break;
    }
}
