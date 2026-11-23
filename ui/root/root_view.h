#pragma once

#include "setup/setup_view.h"
#include "storage/vault.h"
#include "unlock/unlock_view.h"
#include "vault/vault_view.h"

#include <QMainWindow>
#include <QStackedWidget>
#include <QTimer>


namespace Ui {
    class RootView;
}

class RootView : public QMainWindow
{
    Q_OBJECT

public:
    explicit RootView(QWidget *parent = nullptr);
    ~RootView();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onSetupSuccess();
    void onUnlockSuccess();
    void onLockRequested();

private:
    Ui::RootView *ui;

    QStackedWidget *m_stacked_widget = nullptr;
    SetupView *m_setup_view = nullptr;
    UnlockView *m_unlock_view = nullptr;
    VaultView *m_vault_view = nullptr;

    Vault m_vault;
    QTimer m_timer;

    void showSetupView();
    void showUnlockView();
    void showVaultView();
};
