/*
 * Linkpoint Viewer for Linux — viewport host widget
 * (mirror cycle 617).
 * SPDX-License-Identifier: MIT
 */
#include "linkpoint_linux/ViewportHostWidget.h"

#include <QEvent>
#include <QSettings>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "linkpoint_linux/RenderAttemptRecoveryPolicy.h"
#include "linkpoint_linux/Strings.h"

namespace linkpoint {

ViewportHostWidget::ViewportHostWidget(QWidget* parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("world_viewport_host"));
    auto* layout = new QVBoxLayout(this);
    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName(
        QStringLiteral("world_viewport_title"));
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_detailLabel = new QLabel(this);
    m_detailLabel->setObjectName(
        QStringLiteral("world_viewport_detail"));
    m_detailLabel->setAlignment(Qt::AlignCenter);
    m_detailLabel->setWordWrap(true);
    m_graphicsButton = new QPushButton(this);
    m_graphicsButton->setObjectName(
        QStringLiteral("world_viewport_graphics_settings"));
    layout->addStretch();
    layout->addWidget(m_titleLabel);
    layout->addWidget(m_detailLabel);
    layout->addWidget(m_graphicsButton, 0, Qt::AlignCenter);
    layout->addStretch();
    connect(m_graphicsButton, &QPushButton::clicked, this,
            &ViewportHostWidget::graphicsSettingsRequested);
    refresh();
}

void ViewportHostWidget::setExperimentalOptIn(bool enabled) {
    if (m_experimentalOptIn == enabled) return;
    const int wasKind = engineKind();
    const auto was = snapshot();
    // c642 D-C642-4: record a mid-flight opt-in
    // switch in the gate; main persists the
    // value but must not clear the marker while
    // renderAttemptInFlight().
    m_gate.optInSwitched(enabled);
    // c643 D-C643-3: re-toggle resets a terminal
    // gate (Unavailable retry path, D-C642-4);
    // mid-flight it never resets.
    if (renderattemptconsumer::shouldReset(
            renderattemptconsumer::ResetTrigger::
                OptInToggle,
            m_gate.inFlight(), m_gate.state())) {
        m_gate.reset();
        // c644 D-C644-1: resetting away from a
        // Ready gate retires its surface too.
        m_surfaceAvailable =
            renderattemptsurface::surfaceAfterReset(
                true, m_surfaceAvailable);
        m_notice = renderattemptconsumer::Notice::None;
    }
    m_experimentalOptIn = enabled;
    refresh();
    emitChanged(was);
    emit experimentalOptInChanged(enabled);
    if (engineKind() != wasKind)
        emit engineKindChanged(engineKind());
}

void ViewportHostWidget::setSessionActive(bool active) {
    // Cycle 621: the surface belongs to the session.
    // Ending it clears surfaceAvailable even if
    // sessionActive was already false (stale feed), so
    // the next login cannot inherit a phantom surface.
    bool surfaceCleared = false;
    const auto was = snapshot();
    // c642: session end drops the surface, never
    // the render-attempt marker.
    if (!active) m_gate.sessionEnded();
    if (!active && m_surfaceAvailable) {
        m_surfaceAvailable = false;
        surfaceCleared = true;
    }
    if (m_sessionActive == active) {
        if (surfaceCleared) {
            refresh();
            emitChanged(was);
        }
        return;
    }
    m_sessionActive = active;
    // c643 D-C643-3: a new session resets a
    // terminal gate; session end alone does not
    // (kept marker survives, D-C642-3).
    if (active &&
        renderattemptconsumer::shouldReset(
            renderattemptconsumer::ResetTrigger::
                NewSession,
            m_gate.inFlight(), m_gate.state())) {
        m_gate.reset();
        m_surfaceAvailable =
            renderattemptsurface::surfaceAfterReset(
                true, m_surfaceAvailable);
        m_notice = renderattemptconsumer::Notice::None;
    }
    refresh();
    // c644 D-C644-2: the reset's state change
    // is notified, never silent (c643 gap).
    emitChanged(was);
    emit sessionActiveChanged(active);
}

void ViewportHostWidget::setSurfaceAvailable(bool available) {
    // Cycle 621: no session, no surface -- a feed
    // arriving logged-out is refused, never stored.
    // c643 D-C643-4: also no ready gate, no
    // surface -- a feed cannot bypass the
    // render-attempt gate and invent one.
    const bool normalized =
        available &&
        renderattemptconsumer::surfaceAllowed(
            m_sessionActive, m_gate.state());
    if (m_surfaceAvailable == normalized) return;
    m_surfaceAvailable = normalized;
    refresh();
    emit surfaceAvailableChanged(normalized);
}

void ViewportHostWidget::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange) refresh();
    QWidget::changeEvent(event);
}

// One refresh derives every visible string from the observed
// state, so no label can go stale against its property.
void ViewportHostWidget::refresh() {
    const viewportstaged::UnavailableHost host =
        viewportstaged::unavailableHost(true);
    const QString title =
        lpTr(Strings::kWorld, host.title);
    setAccessibleName(title);
    m_titleLabel->setText(title);
    m_graphicsButton->setText(
        lpTr(Strings::kWorld, host.button));
    // The graphics affordance only makes sense once a
    // session could show a surface; before login the detail
    // says so instead of blaming the system.
    m_graphicsButton->setEnabled(m_sessionActive);
    if (!m_sessionActive) {
        m_detailLabel->setText(lpTr(
            Strings::kWorld,
            "Log in to enter the world."));
        return;
    }
    if (m_surfaceAvailable) {
        m_detailLabel->clear();
        return;
    }
    // c643 D-C643-2: a typed notice outranks the
    // engine-name line -- after a fallback the
    // detail must not name the experimental
    // engine as if it were in use. Canonical
    // source retranslated here, never frozen.
    if (m_notice !=
        renderattemptconsumer::Notice::None) {
        m_detailLabel->setText(lpTr(
            Strings::kWorld,
            renderattemptconsumer::noticeSource(
                m_notice)));
        return;
    }
    // Name the selected engine (the c614 comment promised
    // this; the inline widget never did).
    const QString engine =
        engineKind() == static_cast<int>(
                            viewportstaged::Engine::
                                ExperimentalFilament)
            ? lpTr(Strings::kSettings,
                   "Experimental Filament engine")
            : lpTr(Strings::kSettings, "Proven engine");
    m_detailLabel->setText(
        lpTr(Strings::kWorld, host.detail) +
        QStringLiteral(" (") + engine + QStringLiteral(")"));
}

renderattemptsurface::Snapshot
ViewportHostWidget::snapshot() const {
    return {m_gate.state(), m_gate.inFlight(),
            m_surfaceAvailable, m_notice};
}

void ViewportHostWidget::emitChanged(
    const renderattemptsurface::Snapshot& was) {
    const auto plan =
        renderattemptsurface::notifyPlan(was,
                                         snapshot());
    if (plan.inFlight)
        emit renderAttemptInFlightChanged(
            m_gate.inFlight());
    if (plan.state)
        emit renderAttemptStateChanged(
            renderAttemptState());
    if (plan.surface)
        emit surfaceAvailableChanged(
            m_surfaceAvailable);
    if (plan.notice)
        emit renderAttemptNoticeChanged(
            static_cast<int>(m_notice));
}

int ViewportHostWidget::beginRenderAttempt() {
    namespace ra = linkpoint::renderattempt;
    namespace rc = linkpoint::renderattemptconsumer;
    const ra::Engine selected =
        engineKind() == static_cast<int>(
                            viewportstaged::Engine::
                                ExperimentalFilament)
            ? ra::Engine::ExperimentalFilament
            : ra::Engine::Proven;
    const auto was = snapshot();
    const auto plan =
        m_gate.begin(selected, m_sessionActive);
    if (!plan.accepted)
        return static_cast<int>(rc::Directive::Refused);
    // c644 D-C644-1: accepted begin retires
    // any previous surface atomically.
    m_surfaceAvailable =
        renderattemptsurface::surfaceAfterBegin(
            true, m_surfaceAvailable);
    m_notice = rc::Notice::None;
    if (!plan.writeMarker) {
        refresh();
        emitChanged(was);
        return static_cast<int>(
            rc::directiveForBegin(plan, selected));
    }
    // D-C641-3 / D-C642-2: marker durable before
    // any native creation, or no native attempt.
    QSettings settings(QStringLiteral("Linkpoint"),
                       QStringLiteral("Linkpoint Viewer"));
    settings.setValue(
        QString::fromUtf8(ra::kMarkerKey),
        QString::fromUtf8(ra::kMarkerValue));
    settings.sync();
    const bool syncOk =
        settings.status() == QSettings::NoError;
    const auto verdict = m_gate.confirmBegin(syncOk);
    const rc::Directive directive =
        rc::directiveForConfirm(verdict);
    if (!syncOk) {
        // Remove the in-memory marker so a later
        // unrelated sync cannot persist it.
        settings.remove(
            QString::fromUtf8(ra::kMarkerKey));
        settings.sync();
        if (settings.status() != QSettings::NoError)
            qWarning("Linkpoint: render-attempt "
                     "marker cleanup not durable "
                     "(QSettings status %d)",
                     static_cast<int>(
                         settings.status()));
        qWarning("Linkpoint: render-attempt marker "
                 "not durable; proven engine this "
                 "launch, no unmarked native attempt");
    }
    m_notice = rc::noticeForDirective(
        directive, verdict.keepMarker);
    refresh();
    emitChanged(was);
    return static_cast<int>(directive);
}

int ViewportHostWidget::resolveRenderAttempt(
    int outcome) {
    namespace ra = linkpoint::renderattempt;
    namespace rc = linkpoint::renderattemptconsumer;
    // c643 D-C643-4: invalid outcome refused
    // before the gate is touched.
    if (!rc::validOutcome(outcome))
        return static_cast<int>(rc::Directive::Refused);
    const auto was = snapshot();
    const auto oc =
        static_cast<renderattemptgate::Outcome>(outcome);
    const auto action = m_gate.resolve(oc);
    if (!action.accepted)
        return static_cast<int>(rc::Directive::Refused);
    bool clearSyncOk = true;
    if (action.clearMarker) {
        QSettings settings(
            QStringLiteral("Linkpoint"),
            QStringLiteral("Linkpoint Viewer"));
        settings.remove(
            QString::fromUtf8(ra::kMarkerKey));
        if (action.sync) settings.sync();
        clearSyncOk =
            settings.status() == QSettings::NoError;
        if (!clearSyncOk)
            qWarning("Linkpoint: render-attempt "
                     "marker clear not durable "
                     "(QSettings status %d); "
                     "re-derived next launch",
                     static_cast<int>(
                         settings.status()));
    }
    const rc::Directive directive =
        rc::directiveForResolve(action, oc);
    if (action.banner)
        qWarning("Linkpoint: experimental Filament "
                 "engine unavailable; proven engine "
                 "in use");
    // c643: StartProvenFallback is returned to
    // the caller (c642 swallowed it in void);
    // the notice is visible in the detail line.
    // c644 D-C644-1/3: resolve owns the surface
    // write; a non-durable marker clear is a
    // typed visible notice, not qWarning-only.
    m_surfaceAvailable =
        renderattemptsurface::surfaceAfterResolve(
            directive, m_sessionActive);
    m_notice = renderattemptsurface::noticeAfterClear(
        action.clearMarker, clearSyncOk,
        rc::noticeForDirective(directive,
                               action.keepMarker));
    refresh();
    emitChanged(was);
    return static_cast<int>(directive);
}

int ViewportHostWidget::retryRenderAttempt() {
    namespace rc = linkpoint::renderattemptconsumer;
    // c644 D-C644-4: explicit retry consumer;
    // marker untouched, native start remains
    // the begin call at the surface site.
    if (!renderattemptsurface::retryAllowed(
            m_gate.state(), m_sessionActive,
            m_gate.inFlight()))
        return static_cast<int>(
            renderattemptsurface::directiveForRetry(
                false));
    const auto was = snapshot();
    m_gate.reset();
    m_surfaceAvailable =
        renderattemptsurface::surfaceAfterReset(
            true, m_surfaceAvailable);
    m_notice = rc::Notice::None;
    refresh();
    emitChanged(was);
    return static_cast<int>(
        renderattemptsurface::directiveForRetry(true));
}

}  // namespace linkpoint
