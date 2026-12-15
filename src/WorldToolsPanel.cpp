/*
 * Linkpoint Viewer for Linux — world tools panel (cycle 611).
 * SPDX-License-Identifier: MIT
 */
#include "linkpoint_linux/WorldToolsPanel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "linkpoint_linux/Strings.h"

namespace linkpoint {

WorldToolsPanel::WorldToolsPanel(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("world_tools_panel"));
    buildUi();
    retranslate();
    refresh();
}

void WorldToolsPanel::buildUi() {
    auto* layout = new QVBoxLayout(this);
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("world_tools_status"));
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("world_tools_search"));
    m_searchEdit->setClearButtonEnabled(true);
    layout->addWidget(m_searchEdit);

    m_kindBox = new QComboBox(this);
    m_kindBox->setObjectName(QStringLiteral("world_tools_kind"));
    layout->addWidget(m_kindBox);

    m_forSaleBox = new QCheckBox(this);
    m_forSaleBox->setObjectName(QStringLiteral("world_tools_for_sale"));
    layout->addWidget(m_forSaleBox);

    m_results = new QListWidget(this);
    m_results->setObjectName(QStringLiteral("world_tools_results"));
    layout->addWidget(m_results);

    m_deleteButton = new QPushButton(this);
    m_deleteButton->setObjectName(QStringLiteral("world_tools_delete"));
    m_returnButton = new QPushButton(this);
    m_returnButton->setObjectName(QStringLiteral("world_tools_return"));
    m_unpackButton = new QPushButton(this);
    m_unpackButton->setObjectName(QStringLiteral("world_tools_unpack"));
    layout->addWidget(m_deleteButton);
    layout->addWidget(m_returnButton);
    layout->addWidget(m_unpackButton);

    connect(m_searchEdit, &QLineEdit::textChanged, this,
            [this] { refreshResults(); });
    connect(m_kindBox, &QComboBox::currentIndexChanged, this,
            [this] { refreshResults(); });
    connect(m_forSaleBox, &QCheckBox::toggled, this,
            [this] { refreshResults(); });
    connect(m_deleteButton, &QPushButton::clicked, this, [this] {
        confirmAndEmit(worldtools::DestructiveVerb::DeleteObject);
    });
    connect(m_returnButton, &QPushButton::clicked, this, [this] {
        confirmAndEmit(worldtools::DestructiveVerb::ReturnParcelObjects);
    });
    connect(m_unpackButton, &QPushButton::clicked, this, [this] {
        confirmAndEmit(worldtools::DestructiveVerb::UnpackTempBox);
    });
    setTabOrder(m_searchEdit, m_kindBox);
    setTabOrder(m_kindBox, m_forSaleBox);
    setTabOrder(m_forSaleBox, m_results);
}

void WorldToolsPanel::retranslate() {
    setAccessibleName(lpTr(Strings::kWorld, "World tools"));
    m_searchEdit->setPlaceholderText(
        lpTr(Strings::kWorld, "Search this area"));
    m_searchEdit->setAccessibleName(
        lpTr(Strings::kWorld, "Search this area"));
    const int kind = m_kindBox->currentIndex();
    m_kindBox->clear();
    m_kindBox->addItem(lpTr(Strings::kWorld, "All"),
                       static_cast<int>(worldtools::AreaKind::All));
    m_kindBox->addItem(lpTr(Strings::kWorld, "Objects"),
                       static_cast<int>(worldtools::AreaKind::Objects));
    m_kindBox->addItem(lpTr(Strings::kWorld, "Avatars"),
                       static_cast<int>(worldtools::AreaKind::Avatars));
    m_kindBox->addItem(lpTr(Strings::kWorld, "Animesh"),
                       static_cast<int>(worldtools::AreaKind::Animesh));
    if (kind >= 0) m_kindBox->setCurrentIndex(kind);
    m_forSaleBox->setText(lpTr(Strings::kWorld, "For sale only"));
    m_deleteButton->setText(lpTr(Strings::kWorld, "Delete object"));
    m_returnButton->setText(
        lpTr(Strings::kWorld, "Return parcel objects"));
    m_unpackButton->setText(lpTr(Strings::kWorld, "Unpack box"));
}

void WorldToolsPanel::setCapabilities(
    const worldtools::Capabilities& caps, bool probePending) {
    m_caps = caps;
    m_probePending = probePending;
    refresh();
}

void WorldToolsPanel::setAreaEntries(
    std::vector<worldtools::AreaEntry> entries) {
    m_entries = std::move(entries);
    refreshResults();
}

void WorldToolsPanel::refresh() {
    using worldtools::VerbState;
    auto apply = [this](QPushButton* button, bool capLive) {
        const VerbState state = worldtools::verbState(
            capLive, m_probePending, /*destructive=*/true,
            /*confirmed=*/false);
        // NeedsConfirmation is clickable: the click asks first.
        button->setEnabled(state == VerbState::NeedsConfirmation ||
                           state == VerbState::Enabled);
    };
    apply(m_deleteButton, m_caps.deleteObject);
    apply(m_returnButton, m_caps.returnParcelObjects);
    apply(m_unpackButton, worldtools::supportsSlice1Unpack(m_caps));
    const int live = worldtools::capabilityCount(m_caps);
    if (live == worldtools::kCapabilityCount) {
        m_statusLabel->setText(
            lpTr(Strings::kWorld, "World tools ready"));
    } else if (m_probePending) {
        m_statusLabel->setText(lpTr(
            Strings::kWorld,
            "World tools pending: waiting for the core library"));
    } else {
        m_statusLabel->setText(lpTr(
            Strings::kWorld,
            "World tools read-only: core verbs unavailable"));
    }
    refreshResults();
}

void WorldToolsPanel::refreshResults() {
    if (!m_results) return;
    m_results->clear();
    const auto kind = static_cast<worldtools::AreaKind>(
        m_kindBox->currentData().toInt());
    const std::string query = m_searchEdit->text().toStdString();
    for (const auto& e : m_entries) {
        if (!worldtools::areaMatches(query, kind,
                                     m_forSaleBox->isChecked(), e))
            continue;
        QString label = QString::fromStdString(
            e.name.empty() ? e.fullId : e.name);
        if (worldtools::isForSale(e.saleType)) {
            label += QStringLiteral(" — ");
            label += lpTr(Strings::kWorld,
                          worldtools::saleTypeLabel(e.saleType));
        }
        m_results->addItem(label);
    }
}

void WorldToolsPanel::confirmAndEmit(worldtools::DestructiveVerb verb) {
    const auto answer = QMessageBox::question(
        this, lpTr(Strings::kWorld, "World tools"),
        lpTr(Strings::kWorld, "Are you sure? This cannot be undone."));
    if (answer != QMessageBox::Yes) return;
    // Re-check the verb's own cap at emit time: caps may have
    // dropped while the confirmation was open.
    if (!worldtools::destructiveVerbAllowed(verb, m_caps,
                                            /*confirmed=*/true))
        return;
    switch (verb) {
    case worldtools::DestructiveVerb::DeleteObject:
        emit deleteObjectRequested();
        break;
    case worldtools::DestructiveVerb::ReturnParcelObjects:
        emit returnParcelObjectsRequested();
        break;
    case worldtools::DestructiveVerb::UnpackTempBox:
        emit unpackRequested();
        break;
    }
}

void WorldToolsPanel::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange) {
        retranslate();
        refresh();
    }
    QWidget::changeEvent(event);
}

} // namespace linkpoint
