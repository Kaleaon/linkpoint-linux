/*
 * Linkpoint Viewer for Linux — friends panel (cycle 639).
 *
 * SPDX-License-Identifier: MIT
 *
 * Real Qt 6 entry point consuming the c638 narrow-panel
 * plan (FriendsNarrowPanelPolicy.h) through the Qt-free
 * single-owner state (FriendsPanelPolicy.h, D-C639-1..4):
 * stacked own-name header (full panel width, single line,
 * elide-right, objectName friends_self_name_header),
 * conference / own-profile actions flowing underneath,
 * and an All/Online/Offline segmented filter bar that
 * scrolls on PANEL width < 360 (resizeEvent measures this
 * widget, never the window) with whole labels and the
 * selected/focused tab brought into view. Entries arrive
 * pre-sorted from the session layer (c613 merger); until
 * the base .so probe answers (U-66 pending) the panel is
 * probe-pending with actions disabled — never fake-live.
 * The panel emits requests only; it performs no protocol
 * verb. Qt 6 / moc compile is PENDING (no Qt on this VM),
 * labelled, not claimed.
 */
#ifndef LINKPOINT_LINUX_FRIENDSPANEL_H
#define LINKPOINT_LINUX_FRIENDSPANEL_H

#include <QWidget>

#include <vector>

#include "linkpoint_linux/FriendsPanelPolicy.h"

class QLabel;
class QListWidget;
class QPushButton;
class QScrollArea;

namespace linkpoint {

class FriendsPanel : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool probePending READ probePending
               NOTIFY probePendingChanged)
    Q_PROPERTY(int filterIndex READ filterIndex
               NOTIFY filterIndexChanged)
    Q_PROPERTY(int resultCount READ resultCount
               NOTIFY resultCountChanged)
    Q_PROPERTY(bool scrollMode READ scrollMode
               NOTIFY scrollModeChanged)

public:
    explicit FriendsPanel(QWidget* parent = nullptr);

    bool probePending() const { return m_state.probePending(); }
    int filterIndex() const {
        return static_cast<int>(m_state.filter());
    }
    int resultCount() const { return m_state.visibleCount(); }
    bool scrollMode() const {
        return m_state.segmentedPlan().scroll;
    }

    // Session layer feeds identity + merged entries; equal
    // values notify nothing (D-C639-1).
    void setSelfName(const QString& name);
    void setEntries(
        std::vector<friendspanel::FriendEntry> entries);
    void setProbePending(bool pending);
    // c621/D-C639-4: logout/account switch clears the panel.
    void resetSessionState();
    void refresh();

signals:
    void probePendingChanged(bool pending);
    void filterIndexChanged(int index);
    void resultCountChanged(int count);
    void scrollModeChanged(bool scroll);
    void conferenceRequested();
    void ownProfileRequested();

protected:
    void changeEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void buildUi();
    void retranslate();
    void refreshHeader();
    void refreshRows();
    void applySegmentedPlan();
    void selectFilter(friendspanel::FriendsFilter filter);

    friendspanel::FriendsPanelState m_state;

    QLabel* m_nameLabel = nullptr;
    QLabel* m_statusLabel = nullptr;
    QPushButton* m_conferenceButton = nullptr;
    QPushButton* m_profileButton = nullptr;
    QScrollArea* m_filterScroll = nullptr;
    QWidget* m_filterBar = nullptr;
    QPushButton* m_filterButtons[3] = {};
    QListWidget* m_rows = nullptr;
};

} // namespace linkpoint

#endif // LINKPOINT_LINUX_FRIENDSPANEL_H
