#include "setup_view.h"
#include "ui_setup_view.h"

#include "common/widget_utils.h"

#include <QMessageBox>


SetupView::SetupView(Vault* const p_vault, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SetupView)
    , m_pvault(p_vault)
{
    if (!m_pvault)
        qFatal("SetupView: vault is null");

    ui->setupUi(this);

    ui->passwordLineEdit->setEchoMode(QLineEdit::Password);
    ui->confirmPasswordLineEdit->setEchoMode(QLineEdit::Password);

    addVisibilityToggle(ui->passwordLineEdit);
    addVisibilityToggle(ui->confirmPasswordLineEdit);

    connect(ui->submitButton, &QPushButton::clicked, this, &SetupView::onSubmitButtonClicked);
    connect(ui->passwordLineEdit, &QLineEdit::returnPressed, ui->confirmPasswordLineEdit, qOverload<>(&QWidget::setFocus));
    connect(ui->confirmPasswordLineEdit, &QLineEdit::returnPressed, this, &SetupView::onSubmitButtonClicked);
}

SetupView::~SetupView()
{
    delete ui;
}

void SetupView::onSubmitButtonClicked()
{
    QString password = ui->passwordLineEdit->text();
    QString confirmPassword = ui->confirmPasswordLineEdit->text();

    if (password.isEmpty() || confirmPassword.isEmpty())
    {
        QMessageBox::warning(this, "Error", "All fields must be filled in!");
        return;
    }

    if (password != confirmPassword)
    {
        QMessageBox::warning(this, "Error", "The passwords do not match!");
        return;
    }

    int rc = m_pvault->setup(password);
    ui->passwordLineEdit->clear();
    ui->confirmPasswordLineEdit->clear();

    switch (rc) {
    case VAULT_OK:
        emit setupSuccess();
        break;
    case VAULT_EXISTS:
        QMessageBox::warning(this, "Error", "A vault already exists!");
        break;
    case VAULT_CRYPTO:
        QMessageBox::critical(this, "Error", "Can't derive the key!");
        break;
    case VAULT_IO:
        QMessageBox::critical(this, "Error", "Can't save the KDF parameters!");
        break;
    case VAULT_DB:
        QMessageBox::critical(this, "Error", "Can't create the database!");
        break;
    default:
        QMessageBox::critical(this, "Error", QString("Unexpected error (code %1)!").arg(rc));
        break;
    }
}
