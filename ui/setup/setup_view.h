#pragma once


#include "storage/vault.h"

#include <QWidget>


namespace Ui {
    class SetupView;
}

class SetupView : public QWidget
{
    Q_OBJECT

public:
    explicit SetupView(Vault* const p_vault, QWidget *parent = nullptr);
    ~SetupView();

signals:
    void setupSuccess();

private slots:
    void onSubmitButtonClicked();

private:
    Ui::SetupView *ui;
    Vault* const m_pvault;
};
