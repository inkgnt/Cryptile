#include "setup_view.h"
#include "ui_setup_view.h"

#include "common/paths.h"
#include "crypto/kdf_params.h"
#include "crypto/kdf.h"
#include "common/widget_utils.h"
#include "storage/database_manager.h"

#include <QMessageBox>


SetupView::SetupView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SetupView)
{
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

    KdfParams params;
    if(!newKdfParams(params))
    {
        QMessageBox::warning(this, "Error", "Can't create KDF parameters!");
        return;
    }

    if(!saveKdfParams(dataPath(KDF_FILE_NAME), params))
    {
        QMessageBox::warning(this, "Error", "Can't save KDF parameters to file!");
        return;
    }

    std::uint8_t* key = new std::uint8_t[DB_KEY_SIZE];

    if(!deriveKey(password, params, key, DB_KEY_SIZE))
    {
        QMessageBox::warning(this, "Error", "Can't derive key!");
        delete[] key;
        return;
    }

    int rc = DatabaseManager::instance().createDatabase(dataPath(DB_FILE_NAME), key, DB_KEY_SIZE);
    delete[] key;

    if (rc == SQLITE_MISUSE)
    {
        QMessageBox::critical(this, "Error", "Database already exists!");
        return;
    }
    else if (rc == SQLITE_CANTOPEN)
    {
        QMessageBox::critical(this, "Error", "Can't create the database file!");
        return;
    }
    else if (rc != SQLITE_OK)
    {
        QMessageBox::critical(this, "Error", "Can't create database: " + QString::fromUtf8(sqlite3_errstr(rc)));
        return;
    }

    ui->passwordLineEdit->clear();
    ui->confirmPasswordLineEdit->clear();

    emit setupSuccess();
}
