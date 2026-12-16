/*
 * Linkpoint Viewer for Linux — viewport host widget
 * (mirror cycle 617).
 *
 * SPDX-License-Identifier: MIT
 *
 * Real Qt 6 entry point for the c614 staged-viewport host
 * (ViewportStagedMigration.h) under the c615/c616 observable
 * contract (ObservableMigration.h D-C617-1..3). Previously
 * main.cpp built a plain QWidget inline: the selectEngine()
 * result was Q_UNUSED (the comment claimed the engine was
 * named in the detail line — it was not), the experimental
 * opt-in lived in three copies (a const snapshot, QSettings,
 * the menu action) and toggling it never recomputed the
 * selection or the detail text, and title/detail/accessible
 * name never retranslated. This widget is the ONE owner of
 * that state: Q_PROPERTYs with NOTIFY + equality guards,
 * engineKind computed from the opt-in (derived, never a
 * stored duplicate — the c617 origin's groupNames rule),
 * retranslation on LanguageChange, session binding from
 * main. No Filament Vulkan surface or base .so exists yet
 * (U-66), so surfaceAvailable stays false and the host
 * honestly shows the unavailable state, naming the selected
 * engine; it never fakes a live 3D view.
 */
#ifndef LINKPOINT_LINUX_VIEWPORTHOSTWIDGET_H
#define LINKPOINT_LINUX_VIEWPORTHOSTWIDGET_H

#include <QWidget>

#include "linkpoint_linux/RenderAttemptConsumerPolicy.h"
#include "linkpoint_linux/RenderAttemptGatePolicy.h"
#include "linkpoint_linux/RenderAttemptSurfacePolicy.h"
#include "linkpoint_linux/ViewportStagedMigration.h"

class QLabel;
class QPushButton;

namespace linkpoint {

class ViewportHostWidget : public QWidget {
    Q_OBJECT
    // Cycle 617: UI-read host state as observed properties.
    // experimentalOptIn is the Bindable case (the Settings
    // action writes it); engineKind is computed from it.
    Q_PROPERTY(bool experimentalOptIn READ experimentalOptIn
               WRITE setExperimentalOptIn
               NOTIFY experimentalOptInChanged)
    Q_PROPERTY(bool sessionActive READ sessionActive
               WRITE setSessionActive
               NOTIFY sessionActiveChanged)
    Q_PROPERTY(bool surfaceAvailable READ surfaceAvailable
               WRITE setSurfaceAvailable
               NOTIFY surfaceAvailableChanged)
    Q_PROPERTY(int engineKind READ engineKind
               NOTIFY engineKindChanged)
    // Cycle 642: single-flight render-attempt
    // gate (D-C642-1..4). True while a native
    // engine creation attempt is armed; main
    // must not clear the marker then.
    Q_PROPERTY(bool renderAttemptInFlight READ
                   renderAttemptInFlight NOTIFY
                       renderAttemptInFlightChanged)
    // Cycle 643: typed gate state + visible
    // notice (D-C643-2), never qWarning-only.
    Q_PROPERTY(int renderAttemptState READ
                   renderAttemptState NOTIFY
                       renderAttemptStateChanged)
    Q_PROPERTY(int renderAttemptNotice READ
                   renderAttemptNotice NOTIFY
                       renderAttemptNoticeChanged)

public:
    explicit ViewportHostWidget(QWidget* parent = nullptr);

    bool experimentalOptIn() const { return m_experimentalOptIn; }
    bool sessionActive() const { return m_sessionActive; }
    bool surfaceAvailable() const { return m_surfaceAvailable; }
    // Computed (D-C617-1): derived from the opt-in through
    // the c614 selection, never stored beside it.
    int engineKind() const {
        return static_cast<int>(viewportstaged::selectEngine(
                                    viewportstaged::Tier::Full,
                                    m_experimentalOptIn)
                                    .engine);
    }

    void setExperimentalOptIn(bool enabled);
    void setSessionActive(bool active);
    void setSurfaceAvailable(bool available);
    bool renderAttemptInFlight() const {
        return m_gate.inFlight();
    }
    // Cycle 642 Qt consumer for c640/c641: the
    // future Filament Vulkan surface creation
    // (U-66, not built yet) calls begin before
    // native creation and resolve after; begin
    // returns false when native creation must
    // not proceed (no session, duplicate attempt,
    // or marker sync failure -> proven+banner).
    // Outcome: 0 ready, 1 failed, 2 cancelled
    // (renderattemptgate::Outcome); invalid
    // values are refused untouched (D-C643-4).
    // Both return a renderattemptconsumer::
    // Directive int (D-C643-1): refusal and
    // proven fallback are distinct values, and
    // StartProvenFallback tells the caller to
    // start the armed fallback attempt.
    // Nothing calls these yet -- arming a marker
    // with no native attempt would falsely
    // revert the opt-in next launch (U-66).
    int beginRenderAttempt();
    int resolveRenderAttempt(int outcome);
    // Cycle 644: explicit retry (D-C644-4).
    // Resets a terminal gate and clears the
    // surface/notice without touching the
    // marker; returns a Directive int
    // (RetryArmed, or Refused when retry is
    // not allowed). Native start remains
    // beginRenderAttempt at the surface site.
    int retryRenderAttempt();
    int renderAttemptState() const {
        return static_cast<int>(m_gate.state());
    }
    int renderAttemptNotice() const {
        return static_cast<int>(m_notice);
    }

signals:
    void experimentalOptInChanged(bool enabled);
    void sessionActiveChanged(bool active);
    void surfaceAvailableChanged(bool available);
    void engineKindChanged(int kind);
    void graphicsSettingsRequested();
    void renderAttemptInFlightChanged(bool inFlight);
    void renderAttemptStateChanged(int state);
    void renderAttemptNoticeChanged(int notice);

protected:
    void changeEvent(QEvent* event) override;

private:
    void refresh();
    // Cycle 644 D-C644-2: one notify plan for
    // every gate/surface/notice mutation.
    renderattemptsurface::Snapshot snapshot() const;
    void emitChanged(
        const renderattemptsurface::Snapshot& was);

    bool m_experimentalOptIn = viewportstaged::kOptInDefault;
    bool m_sessionActive = false;
    bool m_surfaceAvailable = false;  // U-66: no surface yet
    renderattemptgate::Gate m_gate;
    renderattemptconsumer::Notice m_notice =
        renderattemptconsumer::Notice::None;

    QLabel* m_titleLabel = nullptr;
    QLabel* m_detailLabel = nullptr;
    QPushButton* m_graphicsButton = nullptr;
};

} // namespace linkpoint

#endif // LINKPOINT_LINUX_VIEWPORTHOSTWIDGET_H
