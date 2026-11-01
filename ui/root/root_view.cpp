#include "root_view.h"
#include "ui_root_view.h"

#include "common/paths.h"

RootView::RootView(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::RootView)
{
    ui->setupUi(this);

    stack = new QStackedWidget(this);

    if (!QFile::exists(dataPath(DB_FILE_NAME)))
        showSetupView();
    else
        showUnlockView();

    setCentralWidget(stack);
}

RootView::~RootView()
{
    delete ui;
}

void RootView::onSetupSuccess()
{
    showUnlockView();

    stack->removeWidget(m_setup);
    m_setup->deleteLater();
    m_setup = nullptr;
}

void RootView::onUnlockSuccess()
{
    m_vault = new class VaultView(stack);

    connect(m_vault, &VaultView::lockRequested, this, &RootView::onLockRequested);

    stack->addWidget(m_vault);
    stack->setCurrentWidget(m_vault);

    stack->removeWidget(m_unlock);
    m_unlock->deleteLater();
    m_unlock = nullptr;
}

void RootView::onLockRequested()
{
    showUnlockView();

    stack->removeWidget(m_vault);
    m_vault->deleteLater();
    m_vault = nullptr;
}

void RootView::showUnlockView()
{
    m_unlock = new UnlockView(stack);
    connect(m_unlock, &UnlockView::unlockSuccess, this, &RootView::onUnlockSuccess);
    stack->addWidget(m_unlock);
    stack->setCurrentWidget(m_unlock);
}
void RootView::showSetupView()
{
    m_setup = new SetupView(stack);
    connect(m_setup, &SetupView::setupSuccess, this, &RootView::onSetupSuccess);
    stack->addWidget(m_setup);
    stack->setCurrentWidget(m_setup);
}
