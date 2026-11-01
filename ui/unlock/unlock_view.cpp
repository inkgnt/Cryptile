#include "unlock_view.h"
#include "common/paths.h"
#include "ui_unlock_view.h"

#include "crypto/kdf_params.h"
#include "crypto/kdf.h"
#include "common/widget_utils.h"
#include "storage/database_manager.h"

#include <QMessageBox>


UnlockView::UnlockView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::UnlockView)
{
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

    KdfParams params;
    if (!loadKdfParams(dataPath(KDF_FILE_NAME), params))
    {
        QMessageBox::critical(this, "Error", "Can't read file with KDF parameters!");
        return;
    }

    auto key = new std::uint8_t[DB_KEY_SIZE];

    if (!deriveKey(password, params, key, DB_KEY_SIZE)) {
        QMessageBox::critical(this, "Error", "Can't derive key!");
        delete[] key;
        return;
    }

    int rc = DatabaseManager::instance().openDatabase(dataPath(DB_FILE_NAME), key, DB_KEY_SIZE);
    delete[] key;

    ui->passwordLineEdit->clear();

    if (rc == SQLITE_NOTADB)
    {
        QMessageBox::warning(this, "Error", "Password is wrong!");
        return;
    }
    else if (rc != SQLITE_OK)
    {
        QMessageBox::critical(this, "Error", "Can't open the database: " + QString::fromUtf8(sqlite3_errstr(rc)));
        return;
    }

    emit unlockSuccess();
}
