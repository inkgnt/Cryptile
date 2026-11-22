#pragma once


#include "storage/vault.h"

#include <QWidget>


namespace Ui {
    class UnlockView;
}

class UnlockView : public QWidget
{
    Q_OBJECT

public:
    explicit UnlockView(Vault* const p_vault, QWidget *parent = nullptr);
    ~UnlockView();

signals:
    void unlockSuccess();

private slots:
    void onUnlockButtonClicked();

private:
    Ui::UnlockView *ui;
    Vault* const m_pvault;
};
