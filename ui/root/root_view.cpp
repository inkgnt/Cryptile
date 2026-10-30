#include "root_view.h"
#include "ui_root_view.h"

#include "crypto/crypto.h"
#include "key_manager/key_manager.h"
#include "storage/database_manager.h"


RootView::RootView(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::RootView)
{
    ui->setupUi(this);

    stack = new QStackedWidget(this);
    setCentralWidget(stack);

    connect(&KeyManager::instance(), &KeyManager::keyCleared, this, &RootView::onKeyCleared);

    if (isHashFileExists())
        showUnlockWidget();
    else
        showSetupWidget();
}

RootView::~RootView()
{
    delete ui;
}

void RootView::onSetupSuccess()
{
    showUnlockWidget();

    stack->removeWidget(m_setup);
    m_setup->deleteLater();
    m_setup = nullptr;
}

void RootView::onLoginSuccess()
{
    QString dbPath = QCoreApplication::applicationDirPath() + "/passDB.sqlite";

    if (!DatabaseManager::instance().openDatabase(dbPath, "TODO"))
    {
        qWarning() << "Failed to open database!";
        return;
    }

    if (!DatabaseManager::instance().createTables())
    {
        qWarning() << "Failed to create tables!";
        return;
    }

    m_vault = new class VaultView(stack);

    connect(m_vault, &VaultView::lockRequested, this, &RootView::onLockRequested);

    stack->addWidget(m_vault);
    stack->setCurrentWidget(m_vault);

    stack->removeWidget(m_unlock);
    m_unlock->deleteLater();
    m_unlock = nullptr;
}

void RootView::onKeyCleared()
{
    showUnlockWidget();

    stack->removeWidget(m_vault);
    m_vault->deleteLater();
    m_vault = nullptr;
}

void RootView::onLockRequested()
{
    KeyManager::instance().clearKey();
}

void RootView::showUnlockWidget()
{
    m_unlock = new UnlockView(stack);
    connect(m_unlock, &UnlockView::loginSuccess, this, &RootView::onLoginSuccess);
    stack->addWidget(m_unlock);
    stack->setCurrentWidget(m_unlock);
}
void RootView::showSetupWidget()
{
    m_setup = new SetupView(stack);
    connect(m_setup, &SetupView::setupSuccess, this, &RootView::onSetupSuccess);
    stack->addWidget(m_setup);
    stack->setCurrentWidget(m_setup);
}
