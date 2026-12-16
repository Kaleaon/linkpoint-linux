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
        setNotice(renderattemptconsumer::Notice::None);
    }
    m_experimentalOptIn = enabled;
    refresh();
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
            emit surfaceAvailableChanged(false);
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
        setNotice(renderattemptconsumer::Notice::None);
    }
    refresh();
    emit sessionActiveChanged(active);
    if (surfaceCleared)
        emit surfaceAvailableChanged(false);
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

void ViewportHostWidget::setNotice(
    renderattemptconsumer::Notice n) {
    if (m_notice == n) return;
    m_notice = n;
    emit renderAttemptNoticeChanged(
        static_cast<int>(m_notice));
}

void ViewportHostWidget::emitGateChanged(
    bool wasInFlight, int wasState) {
    if (m_gate.inFlight() != wasInFlight)
        emit renderAttemptInFlightChanged(
            m_gate.inFlight());
    if (renderAttemptState() != wasState)
        emit renderAttemptStateChanged(
            renderAttemptState());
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
    const bool wasInFlight = m_gate.inFlight();
    const int wasState = renderAttemptState();
    const auto plan =
        m_gate.begin(selected, m_sessionActive);
    if (!plan.accepted)
        return static_cast<int>(rc::Directive::Refused);
    setNotice(rc::Notice::None);
    emitGateChanged(wasInFlight, wasState);
    if (!plan.writeMarker) {
        refresh();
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
        qWarning("Linkpoint: render-attempt marker "
                 "not durable; proven engine this "
                 "launch, no unmarked native attempt");
    }
    setNotice(rc::noticeForDirective(
        directive, verdict.keepMarker));
    emitGateChanged(wasInFlight, wasState);
    refresh();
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
    const bool wasInFlight = m_gate.inFlight();
    const int wasState = renderAttemptState();
    const auto oc =
        static_cast<renderattemptgate::Outcome>(outcome);
    const auto action = m_gate.resolve(oc);
    if (!action.accepted)
        return static_cast<int>(rc::Directive::Refused);
    if (action.clearMarker) {
        QSettings settings(
            QStringLiteral("Linkpoint"),
            QStringLiteral("Linkpoint Viewer"));
        settings.remove(
            QString::fromUtf8(ra::kMarkerKey));
        if (action.sync) settings.sync();
        if (settings.status() != QSettings::NoError)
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
    setNotice(rc::noticeForDirective(
        directive, action.keepMarker));
    emitGateChanged(wasInFlight, wasState);
    refresh();
    return static_cast<int>(directive);
}

}  // namespace linkpoint
