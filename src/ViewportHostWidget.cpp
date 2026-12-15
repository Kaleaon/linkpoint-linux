/*
 * Linkpoint Viewer for Linux — viewport host widget
 * (mirror cycle 617).
 * SPDX-License-Identifier: MIT
 */
#include "linkpoint_linux/ViewportHostWidget.h"

#include <QEvent>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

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
    refresh();
    emit sessionActiveChanged(active);
    if (surfaceCleared)
        emit surfaceAvailableChanged(false);
}

void ViewportHostWidget::setSurfaceAvailable(bool available) {
    // Cycle 621: no session, no surface -- a feed
    // arriving logged-out is refused, never stored.
    const bool normalized = available && m_sessionActive;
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

} // namespace linkpoint
