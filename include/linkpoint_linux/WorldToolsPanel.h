/*
 * Linkpoint Viewer for Linux — world tools panel (cycle 611).
 *
 * SPDX-License-Identifier: MIT
 *
 * Real Qt 6 entry point for the #167 capability-gated world
 * tools contract (WorldTools.h, D-C607-1..7): a dockable
 * desktop panel (keyboard/mouse, AT-SPI names localized via
 * lpTr kWorld) with area search (kind / for-sale / query over
 * worldtools::areaMatches) and the three destructive verbs
 * (delete object, return parcel objects, unpack temp box).
 * A verb is enabled only when its OWN capability is live
 * (worldtools::verbState); absent caps show the honest
 * Pending (probe not answered) or ReadOnly state — never a
 * fake success, and capabilities are never hardcoded live
 * here: the session layer feeds setCapabilities() from the
 * base .so dlsym probe (U-66 pending, so main.cpp starts the
 * panel probe-pending with no caps). Destructive clicks ask
 * for explicit confirmation first and emit only when
 * worldtools::destructiveVerbAllowed() passes; the panel
 * itself performs no protocol verb.
 */
#ifndef LINKPOINT_LINUX_WORLDTOOLSPANEL_H
#define LINKPOINT_LINUX_WORLDTOOLSPANEL_H

#include <QWidget>

#include <vector>

#include "linkpoint_linux/WorldTools.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace linkpoint {

class WorldToolsPanel : public QWidget {
    Q_OBJECT
    // Cycle 616: UI-read panel state as observed
    // properties; caps/entries payloads stay internal
    // (ignored), their derived counts are computed
    // properties. Setters suppress equal values.
    Q_PROPERTY(bool probePending READ probePending
               NOTIFY probePendingChanged)
    Q_PROPERTY(int capabilityCount READ capabilityCount
               NOTIFY capabilityCountChanged)
    Q_PROPERTY(int resultCount READ resultCount
               NOTIFY resultCountChanged)

public:
    explicit WorldToolsPanel(QWidget* parent = nullptr);

    bool probePending() const { return m_probePending; }
    int capabilityCount() const {
        return worldtools::capabilityCount(m_caps);
    }
    int resultCount() const { return m_resultCount; }

    // Session layer feeds probed caps; probePending=true until
    // the base .so probe answers (absent cap != unsupported).
    void setCapabilities(const worldtools::Capabilities& caps,
                         bool probePending);
    void setAreaEntries(std::vector<worldtools::AreaEntry> entries);
    // Cycle 621: caps/entries/search/filters are
    // session-scoped. Reset on every session epoch
    // change so a logout/account switch never shows
    // (or acts on) the prior session's data. Idempotent:
    // resetting an already-reset panel notifies nothing.
    void resetSessionState();
    void refresh();

signals:
    void probePendingChanged(bool pending);
    void capabilityCountChanged(int count);
    void resultCountChanged(int count);
    void deleteObjectRequested();
    void returnParcelObjectsRequested();
    void unpackRequested();

protected:
    void changeEvent(QEvent* event) override;

private:
    void buildUi();
    void retranslate();
    void refreshResults();
    void confirmAndEmit(worldtools::DestructiveVerb verb);

    worldtools::Capabilities m_caps;  // none until probed live
    bool m_probePending = true;
    int m_resultCount = 0;
    std::vector<worldtools::AreaEntry> m_entries;

    QLabel* m_statusLabel = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_kindBox = nullptr;
    QCheckBox* m_forSaleBox = nullptr;
    QListWidget* m_results = nullptr;
    QPushButton* m_deleteButton = nullptr;
    QPushButton* m_returnButton = nullptr;
    QPushButton* m_unpackButton = nullptr;
};

} // namespace linkpoint

#endif // LINKPOINT_LINUX_WORLDTOOLSPANEL_H
