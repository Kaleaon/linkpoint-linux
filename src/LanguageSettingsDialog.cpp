/*
 * Linkpoint Viewer for Linux — language settings (cycle 611).
 * SPDX-License-Identifier: MIT
 */
#include "linkpoint_linux/LanguageSettingsDialog.h"

#include <QEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QShowEvent>
#include <QVBoxLayout>

#include "linkpoint_linux/LanguagePicker.h"
#include "linkpoint_linux/Strings.h"

namespace linkpoint {

LanguageSettingsDialog::LanguageSettingsDialog(
    const QString& selectedTag, const QString& systemTag,
    QWidget* parent)
    : QDialog(parent), m_selectedTag(selectedTag),
      m_systemTag(systemTag) {
    setObjectName(QString::fromUtf8(
        languagepicker::sheetObjectName()));
    setModal(true);
    setMaximumWidth(languagepicker::pickerMaxWidth());
    buildUi();
    retranslate();
    refreshRows();
}

void LanguageSettingsDialog::buildUi() {
    auto* layout = new QVBoxLayout(this);
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QString::fromUtf8(
        languagepicker::searchObjectName()));
    m_searchEdit->setClearButtonEnabled(true);
    layout->addWidget(m_searchEdit);
    m_list = new QListWidget(this);
    layout->addWidget(m_list);
    connect(m_searchEdit, &QLineEdit::textChanged, this,
            [this] { refreshRows(); });
    connect(m_list, &QListWidget::itemActivated, this,
            [this](QListWidgetItem* item) {
                // Update the observed property first:
                // previously m_selectedTag never moved,
                // so a reopened dialog checked the stale
                // row (c616).
                const QString tag =
                    item->data(Qt::UserRole).toString();
                setSelectedTag(tag);
                emit languageSelected(tag);
                accept();
            });
}

void LanguageSettingsDialog::setSelectedTag(
    const QString& tag) {
    if (m_selectedTag == tag) return;  // suppressed
    m_selectedTag = tag;
    emit selectedTagChanged(tag);
    if (m_list) refreshRows();
}

void LanguageSettingsDialog::retranslate() {
    setWindowTitle(lpTr(Strings::kSettings, "Language"));
    setAccessibleName(lpTr(Strings::kSettings, "Language"));
    m_searchEdit->setPlaceholderText(
        lpTr(Strings::kSettings, "Search languages"));
    m_searchEdit->setAccessibleName(
        lpTr(Strings::kSettings, "Search languages"));
}

void LanguageSettingsDialog::refreshRows() {
    namespace lp = languagepicker;
    const QString query = m_searchEdit->text();
    const QString systemLabel =
        lpTr(Strings::kSettings, "System default");
    const auto result = lp::filterLanguages(
        query.toStdString(), systemLabel.toStdString(),
        m_systemTag.toStdString());
    m_list->clear();
    auto addRow = [this](const QString& label, const QString& tag) {
        auto* item = new QListWidgetItem(label, m_list);
        item->setData(Qt::UserRole, tag);
        item->setData(Qt::UserRole + 1,
                      QString::fromStdString(
                          languagepicker::rowObjectName(
                              tag.toStdString())));
        const bool checked = languagepicker::selectedUsesNormalized(
            m_selectedTag.toStdString(), tag.toStdString());
        item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
        item->setSizeHint(QSize(0, languagepicker::desktopRowMinHeight()));
    };
    if (result.showSystem) {
        const QString native = QString::fromStdString(
            lp::systemDefaultNativeName(m_systemTag.toStdString(), ""));
        addRow(systemLabel + QStringLiteral(" (") + native +
                   QStringLiteral(")"),
               QString());
    }
    for (const auto* lang : result.languages)
        addRow(QString::fromUtf8(lang->nativeName),
               QString::fromUtf8(lang->tag));
    if (result.empty()) {
        auto* item = new QListWidgetItem(
            lpTr(Strings::kSettings, "No language matches \"%1\"")
                .arg(query.trimmed()),
            m_list);
        item->setFlags(Qt::NoItemFlags);
    }
}

void LanguageSettingsDialog::showEvent(QShowEvent* event) {
    // Query resets on each open (D-C568-5): a stale filter
    // must not resurrect.
    m_searchEdit->clear();
    refreshRows();
    m_searchEdit->setFocus();
    QDialog::showEvent(event);
}

void LanguageSettingsDialog::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange) {
        retranslate();
        refreshRows();
    }
    QDialog::changeEvent(event);
}

} // namespace linkpoint
