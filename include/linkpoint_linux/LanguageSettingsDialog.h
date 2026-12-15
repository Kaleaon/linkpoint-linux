/*
 * Linkpoint Viewer for Linux — language settings (cycle 611).
 *
 * SPDX-License-Identifier: MIT
 *
 * Real Qt 6 entry point for the #187 localization contract
 * (DailyDriverLocalizationRatchet.h) over the LanguagePicker
 * catalog (D-C568-5): one shared modal picker — search field
 * (autofocus, query resets on every open), System default row
 * first, then the catalog autonyms (never localized, so a
 * user stranded in an unfamiliar UI language recovers by
 * recognising their own script), checked row compared by
 * normalized tag. Selecting emits languageSelected(tag)
 * ("" = system) and dismisses; Esc dismisses with NO change
 * (QDialog reject). Persistence + QTranslator apply live in
 * main.cpp (both pref keys written, live retranslate, no
 * restart). AT-SPI names are localized via lpTr kSettings.
 */
#ifndef LINKPOINT_LINUX_LANGUAGESETTINGSDIALOG_H
#define LINKPOINT_LINUX_LANGUAGESETTINGSDIALOG_H

#include <QDialog>
#include <QString>

class QLineEdit;
class QListWidget;

namespace linkpoint {

class LanguageSettingsDialog : public QDialog {
    Q_OBJECT
    // Cycle 616: selectedTag is UI-read (checked row),
    // so it is a ReadWrite observed property -- the
    // Bindable case -- equality-guarded. systemTag is
    // construction-fixed internal (ignored).
    Q_PROPERTY(QString selectedTag READ selectedTag
               WRITE setSelectedTag
               NOTIFY selectedTagChanged)

public:
    // selectedTag: stored pref ("" = system); systemTag: the
    // captured pre-override system locale tag.
    LanguageSettingsDialog(const QString& selectedTag,
                           const QString& systemTag,
                           QWidget* parent = nullptr);

    QString selectedTag() const { return m_selectedTag; }
    void setSelectedTag(const QString& tag);

signals:
    void languageSelected(const QString& tag);
    void selectedTagChanged(const QString& tag);

protected:
    void showEvent(QShowEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void buildUi();
    void retranslate();
    void refreshRows();

    QString m_selectedTag;
    QString m_systemTag;
    QLineEdit* m_searchEdit = nullptr;
    QListWidget* m_list = nullptr;
};

} // namespace linkpoint

#endif // LINKPOINT_LINUX_LANGUAGESETTINGSDIALOG_H
