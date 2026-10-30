#pragma once

#include "entry_editor/entry_editor_view.h"

#include <QWidget>
#include <QStackedWidget>


namespace Ui {
    class VaultView;
}

class VaultView : public QWidget
{
    Q_OBJECT

public:
    explicit VaultView(QWidget *parent = nullptr);
    ~VaultView();

signals:
    void lockRequested();

private slots:
    void onAddEntryButtonClicked();
    void onDeleteEntryButtonClicked();
    void onImportButtonClicked();
    void onExportButtonClicked();
    void onSettingsButtonClicked();

    void onCloseRequested();

    void applyFilter(const QString &filter);


private:
    Ui::VaultView *ui;

    EntryEditorView *m_entryEditor = nullptr;

    QString m_filter;

    void loadDataToList();
};
