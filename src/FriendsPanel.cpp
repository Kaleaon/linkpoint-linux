/*
 * Linkpoint Viewer for Linux — friends panel (cycle 639).
 * SPDX-License-Identifier: MIT
 * See FriendsPanel.h. Qt 6 / moc compile PENDING (U-66).
 */
#include "linkpoint_linux/FriendsPanel.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

#include "linkpoint_linux/Strings.h"

namespace linkpoint {
namespace fn = friendsnarrow;
namespace fp = friendspanel;

FriendsPanel::FriendsPanel(QWidget* parent)
    : QWidget(parent) {
    buildUi();
    retranslate();
    refresh();
}

void FriendsPanel::buildUi() {
    const fn::FriendsHeaderPlan& header =
        fn::kFriendsHeaderPlan;
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(header.padH, header.padV,
                               header.padH, header.padV);
    layout->setSpacing(header.rowSpacing);

    // D-C638-1: stacked header — name owns its line.
    m_nameLabel = new QLabel(this);
    m_nameLabel->setObjectName(
        QString::fromUtf8(header.objectName));
    m_nameLabel->setWordWrap(false);
    m_nameLabel->setTextFormat(Qt::PlainText);
    layout->addWidget(m_nameLabel);

    // Actions flow underneath, never beside the name.
    auto* actions = new QHBoxLayout();
    actions->setSpacing(header.flowHSpacing);
    m_conferenceButton = new QPushButton(this);
    m_conferenceButton->setObjectName(
        QStringLiteral("friends_conference"));
    m_profileButton = new QPushButton(this);
    m_profileButton->setObjectName(
        QStringLiteral("friends_own_profile"));
    actions->addWidget(m_conferenceButton);
    actions->addWidget(m_profileButton);
    actions->addStretch(1);
    layout->addLayout(actions);

    // Segmented filter bar inside a horizontal scroll
    // area; applySegmentedPlan() decides scroll vs fill
    // from the panel width (D-C638-2/3).
    m_filterBar = new QWidget(this);
    auto* barLayout = new QHBoxLayout(m_filterBar);
    barLayout->setContentsMargins(0, 0, 0, 0);
    barLayout->setSpacing(header.flowHSpacing);
    const char* names[3] = {"friends_filter_all",
                            "friends_filter_online",
                            "friends_filter_offline"};
    for (int i = 0; i < 3; ++i) {
        auto* button = new QPushButton(m_filterBar);
        button->setObjectName(QString::fromUtf8(names[i]));
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setMinimumHeight(fn::kItemMinH);
        m_filterButtons[i] = button;
        barLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this,
                [this, i] {
                    selectFilter(
                        static_cast<fp::FriendsFilter>(i));
                });
        connect(button, &QPushButton::toggled, this,
                [this, button](bool checked) {
                    // D-C639-3: keyboard/AT-SPI focus and
                    // selection stay reachable in scroll
                    // mode — bring the tab into view.
                    if (checked && scrollMode())
                        m_filterScroll->ensureWidgetVisible(
                            button);
                });
    }
    m_filterButtons[0]->setChecked(true);
    m_filterScroll = new QScrollArea(this);
    m_filterScroll->setObjectName(
        QStringLiteral("friends_filter_scroll"));
    m_filterScroll->setWidget(m_filterBar);
    m_filterScroll->setWidgetResizable(true);
    m_filterScroll->setFrameShape(QFrame::NoFrame);
    m_filterScroll->setVerticalScrollBarPolicy(
        Qt::ScrollBarAlwaysOff);
    layout->addWidget(m_filterScroll);

    m_rows = new QListWidget(this);
    m_rows->setObjectName(QStringLiteral("friends_rows"));
    layout->addWidget(m_rows, 1);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(
        QStringLiteral("friends_status"));
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    connect(m_conferenceButton, &QPushButton::clicked,
            this, &FriendsPanel::conferenceRequested);
    connect(m_profileButton, &QPushButton::clicked, this,
            &FriendsPanel::ownProfileRequested);
}

void FriendsPanel::retranslate() {
    m_conferenceButton->setText(
        lpTr(Strings::kSocial, "Conference"));
    m_profileButton->setText(
        lpTr(Strings::kSocial, "My Profile"));
    m_filterButtons[0]->setText(
        lpTr(Strings::kSocial, "All"));
    m_filterButtons[1]->setText(
        lpTr(Strings::kSocial, "Online"));
    m_filterButtons[2]->setText(
        lpTr(Strings::kSocial, "Offline"));
    refreshHeader();
    refreshRows();
}

void FriendsPanel::refreshHeader() {
    // Blank self name -> localized title, never a
    // hardcoded English fallback (D-C638-1).
    const std::string key = m_state.headerNameKey();
    const QString text =
        key == fn::kFriendsTitleKey
            ? lpTr(Strings::kSocial, "Friends")
            : QString::fromStdString(key);
    const int avail = m_nameLabel->width();
    m_nameLabel->setText(
        avail > 0
            ? m_nameLabel->fontMetrics().elidedText(
                  text, Qt::ElideRight, avail)
            : text);
    m_nameLabel->setToolTip(text);
    m_nameLabel->setAccessibleName(text);
    const bool enabled = m_state.actionsEnabled();
    m_conferenceButton->setEnabled(enabled);
    m_profileButton->setEnabled(enabled);
    m_statusLabel->setText(
        m_state.probePending()
            ? lpTr(Strings::kSocial,
                   "Friends list pending session probe")
            : QString());
}

void FriendsPanel::refreshRows() {
    const int before = m_rows->count();
    m_rows->clear();
    for (const auto& e : m_state.visibleEntries()) {
        const QString presence =
            e.online ? lpTr(Strings::kSocial, "Online")
                     : lpTr(Strings::kSocial, "Offline");
        auto* item = new QListWidgetItem(
            QStringLiteral("%1 (%2)")
                .arg(QString::fromStdString(e.name),
                     presence),
            m_rows);
        item->setData(Qt::UserRole,
                      QString::fromStdString(e.id));
    }
    if (m_rows->count() != before)
        emit resultCountChanged(m_rows->count());
}

void FriendsPanel::applySegmentedPlan() {
    const fn::SegmentedPlan& plan = m_state.segmentedPlan();
    m_filterScroll->setHorizontalScrollBarPolicy(
        plan.scroll ? Qt::ScrollBarAsNeeded
                    : Qt::ScrollBarAlwaysOff);
    auto* barLayout =
        qobject_cast<QHBoxLayout*>(m_filterBar->layout());
    for (int i = 0; i < 3; ++i) {
        QPushButton* button = m_filterButtons[i];
        // Scroll mode: whole labels, min 64x48, unweighted.
        // Fill mode: equal weight, no min width (D-C638-3).
        button->setMinimumWidth(plan.itemMinW);
        button->setMinimumHeight(plan.itemMinH);
        if (barLayout)
            barLayout->setStretchFactor(
                button, plan.itemsWeighted ? 1 : 0);
    }
    if (plan.scroll && plan.bringSelectedIntoView) {
        QPushButton* selected =
            m_filterButtons[filterIndex()];
        m_filterScroll->ensureWidgetVisible(selected);
    }
}

void FriendsPanel::selectFilter(fp::FriendsFilter filter) {
    if (!m_state.setFilter(filter)) return;
    m_filterButtons[filterIndex()]->setChecked(true);
    emit filterIndexChanged(filterIndex());
    refreshRows();
}

void FriendsPanel::setSelfName(const QString& name) {
    if (m_state.setSelfName(name.toStdString()))
        refreshHeader();
}

void FriendsPanel::setEntries(
    std::vector<fp::FriendEntry> entries) {
    if (m_state.setEntries(std::move(entries)))
        refreshRows();
}

void FriendsPanel::setProbePending(bool pending) {
    if (!m_state.setProbePending(pending)) return;
    emit probePendingChanged(pending);
    refreshHeader();
}

void FriendsPanel::resetSessionState() {
    if (!m_state.resetSessionState()) return;
    m_filterButtons[0]->setChecked(true);
    emit filterIndexChanged(0);
    emit probePendingChanged(true);
    refresh();
}

void FriendsPanel::refresh() {
    refreshHeader();
    refreshRows();
    applySegmentedPlan();
}

void FriendsPanel::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange)
        retranslate();
    QWidget::changeEvent(event);
}

void FriendsPanel::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    // Panel width, never window width (D-C638-2); churn
    // inside one mode is suppressed (D-C639-3).
    if (m_state.setPanelWidth(event->size().width())) {
        applySegmentedPlan();
        emit scrollModeChanged(scrollMode());
    }
    refreshHeader();  // re-elide the stacked name
}

} // namespace linkpoint
