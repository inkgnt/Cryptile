#pragma once

#include "common/widget_utils.h"
#include "crypto/crypto_params.h"
#include "storage/record.h"

#include <QList>
#include <QWidget>

#include <array>
#include <cstdint>
#include <vector>

namespace Ui {
class EntryEditorView;
}

class EntryEditorView : public QWidget
{
    Q_OBJECT

public:
    explicit EntryEditorView(QWidget *parent = nullptr);

    explicit EntryEditorView(const std::array<std::uint8_t, UUID_SIZE>& uuid,
                             const cryptile_record::RecordMeta& meta, const std::vector<std::uint8_t>& secret,
                             QWidget *parent = nullptr);

    explicit EntryEditorView(const cryptile_record::RecordMeta& meta, const std::vector<std::uint8_t>& secret,
                             QWidget *parent = nullptr);

    ~EntryEditorView();

signals:
    void entryEditorCloseRequested();
    void entryEditorCreateRequested(cryptile_tag::RecordType type,
                                    std::vector<std::uint8_t> nonsecret, std::vector<std::uint8_t> secret);

    void entryEditorUpdateRequested(std::array<std::uint8_t, UUID_SIZE> uuid, cryptile_tag::RecordType type,
                                    std::vector<std::uint8_t> nonsecret, std::vector<std::uint8_t> secret);

private slots:
    void comboIndexChanged(int index);

private:
    Ui::EntryEditorView *ui;

    void init();
    void setFixedType(cryptile_tag::RecordType type);
    bool loadFields(const cryptile_record::RecordMeta& meta, const std::vector<std::uint8_t>& secret,
                    bool readOnly);
    int encodeFields(std::vector<std::uint8_t>& nonsecret, std::vector<std::uint8_t>& secret);

    void clear();

    QList<EditorRow> m_editorRows;
};
