#include "root_view.h"
#include "ui_root_view.h"

namespace {
    constexpr int LOCK_TIMEOUT_MS = 300 * 1000;
}

RootView::RootView(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::RootView)
{
    ui->setupUi(this);

    m_stacked_widget = new QStackedWidget(this);

    m_timer.setSingleShot(true);
    m_timer.setInterval(LOCK_TIMEOUT_MS);
    connect(&m_timer, &QTimer::timeout, this, &RootView::onLockRequested);
    qApp->installEventFilter(this);

    if (m_vault.isDbExists())
        showUnlockView();
    else
        showSetupView();

    setCentralWidget(m_stacked_widget);
}

RootView::~RootView()
{
    qApp->removeEventFilter(this);
    delete ui;
}

bool RootView::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::MouseButtonPress:
    case QEvent::Wheel:
        if (m_timer.isActive())
            m_timer.start();
        break;
    default:
        break;
    }
    return QMainWindow::eventFilter(watched, event);
}

void RootView::onSetupSuccess()
{
    showUnlockView();

    m_stacked_widget->removeWidget(m_setup_view);
    m_setup_view->deleteLater();
    m_setup_view = nullptr;
}

void RootView::onUnlockSuccess()
{
    showVaultView();
    m_timer.start();

    m_stacked_widget->removeWidget(m_unlock_view);
    m_unlock_view->deleteLater();
    m_unlock_view = nullptr;
}

void RootView::onLockRequested()
{
    if (!m_vault_view)
        return;

    m_timer.stop();
    m_vault.close();

    if (QWidget* popup = QApplication::activePopupWidget())
        popup->close();
    if (QWidget* dialog = QApplication::activeModalWidget())
        dialog->close();

    showUnlockView();

    m_stacked_widget->removeWidget(m_vault_view);
    m_vault_view->deleteLater();
    m_vault_view = nullptr;
}

void RootView::showUnlockView()
{
    m_unlock_view = new UnlockView(&m_vault, m_stacked_widget);
    connect(m_unlock_view, &UnlockView::unlockSuccess, this, &RootView::onUnlockSuccess);
    m_stacked_widget->addWidget(m_unlock_view);
    m_stacked_widget->setCurrentWidget(m_unlock_view);
}
void RootView::showSetupView()
{
    m_setup_view = new SetupView(&m_vault, m_stacked_widget);
    connect(m_setup_view, &SetupView::setupSuccess, this, &RootView::onSetupSuccess);
    m_stacked_widget->addWidget(m_setup_view);
    m_stacked_widget->setCurrentWidget(m_setup_view);
}

void RootView::showVaultView()
{
    m_vault_view = new VaultView(&m_vault, m_stacked_widget);
    connect(m_vault_view, &VaultView::lockRequested, this, &RootView::onLockRequested);
    m_stacked_widget->addWidget(m_vault_view);
    m_stacked_widget->setCurrentWidget(m_vault_view);
}
