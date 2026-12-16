/*
 * Linkpoint Viewer for Linux — entry point.
 *
 * SPDX-License-Identifier: MIT
 *
 * Desktop Linux shell: a resizable main window whose first screen is
 * the login dialog. After a successful login the dialog closes and
 * the (still to be built) world view takes the window; logout returns
 * to the login dialog. That return path is the mirror of the Windows
 * 6.0.0 logout-teardown crash: the session is torn down through
 * SessionController::logout() (base lp_logout, then state cleared)
 * before any widget is destroyed, so no render or network object is
 * ever used after its owner is gone.
 *
 * Cycle 611 live wiring: #187 localization — the saved language
 * preference (app_language_tag, legacy app_locale_tags fallback)
 * resolves through LanguagePicker at startup and applies live from
 * Settings -> Language (both keys written, QTranslator swapped,
 * layout direction follows RTL, no restart); #167 world tools —
 * WorldToolsPanel docked in the main window, probe-pending with no
 * capabilities until the base .so dlsym probe answers (U-66).
 */
#include <QAction>
#include <QApplication>
#include <QBuffer>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QImage>
#include <QImageReader>
#include <QImageWriter>
#include <QKeySequence>
#include <QPainter>
#include <QStandardPaths>
#include <QLocale>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QObject>
#include <QSettings>
#include <QSlider>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <QTranslator>
#include <QWidgetAction>
#include <QtGlobal>

#include "linkpoint_base.h"
#include "linkpoint_linux/LanguagePicker.h"
#include "linkpoint_linux/LanguageSettingsDialog.h"
#include "linkpoint_linux/LoginDialog.h"
#include "linkpoint_linux/ObservableMigration.h"
#include "linkpoint_linux/SessionController.h"
#include "linkpoint_linux/SessionRecoveryPolicy.h"
#include "linkpoint_linux/Strings.h"
#include "linkpoint_linux/TeleportFailurePolicy.h"
#include "linkpoint_linux/Version.h"
#include "linkpoint_linux/ViewportHostWidget.h"
#include "linkpoint_linux/ViewportStagedMigration.h"
#include "linkpoint_linux/FriendsPanel.h"
#include "linkpoint_linux/InventoryVerbConsumer.h"
#include "linkpoint_linux/RenderAttemptDurabilityPolicy.h"
#include "linkpoint_linux/RenderAttemptRecoveryPolicy.h"
#include "linkpoint_linux/DockedPaneReopenConsumerPolicy.h"
#include "linkpoint_linux/DockedPaneReopenLifecyclePolicy.h"
#include "linkpoint_linux/SnapshotRendererConsumerPolicy.h"
#include "linkpoint_linux/SnapshotReadyPayloadPolicy.h"
#include "linkpoint_linux/FlexiblePrimStepPolicy.h"
#include "linkpoint_linux/FlexiblePrimConsumerPolicy.h"
#include "linkpoint_linux/UiAudioCuePolicy.h"
#include "linkpoint_linux/UiAudioCueConsumerPolicy.h"
#include "linkpoint_linux/GroupSnoozeConsumerPolicy.h"
#include "linkpoint_linux/GroupSnoozeLifecyclePolicy.h"
#include "linkpoint_linux/UiAudioCueVolumePolicy.h"
#include "linkpoint_linux/WorldToolsPanel.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Linkpoint Viewer");
    QApplication::setOrganizationName("Linkpoint");
    // Canonical shell version: CMake project VERSION, stamped
    // as LINKPOINT_VERSION (cycle 452) — never a literal here.
    QApplication::setApplicationVersion(LINKPOINT_VERSION);
    // Matches packaging/linkpoint.desktop so the running app
    // and its desktop entry are one identity to the shell.
    QApplication::setDesktopFileName("linkpoint");

    // Strings catalogue (#187 / D-C568-7): capture the system
    // locale before any override so returning to System
    // default is exact, then honour the saved preference —
    // previously only QLocale::system() was loaded and a
    // saved app_language_tag was silently ignored. A missing
    // .qm falls back to the English literals — never blank,
    // never a startup failure.
    const QString systemTag = QLocale::system().name();
    QSettings settings("Linkpoint", "Linkpoint Viewer");
    QString selectedTag = QString::fromStdString(
        linkpoint::languagepicker::initialTag(
            settings.value(
                        linkpoint::languagepicker::prefKey())
                .toString()
                .toStdString(),
            settings.value(
                        linkpoint::languagepicker::legacyPrefKey())
                .toString()
                .toStdString()));
    QTranslator translator;
    auto applyLanguage = [&](const QString& tag) {
        namespace lp = linkpoint::languagepicker;
        const auto& active = lp::resolveActive(
            tag.toStdString(), systemTag.toStdString());
        app.removeTranslator(&translator);
        const std::string file = lp::translatorFile(active.tag);
        if (!file.empty() &&
            translator.load(QString::fromStdString(file),
                            QCoreApplication::applicationDirPath()))
            app.installTranslator(&translator);
        QLocale::setDefault(QLocale(QString::fromUtf8(active.tag)));
        app.setLayoutDirection(
            lp::isRtlLanguage(tag.toStdString(),
                              systemTag.toStdString())
                ? Qt::RightToLeft
                : Qt::LeftToRight);
    };
    applyLanguage(selectedTag);

    // Cycle 668 (c667 consumer): UI audio cues.
    // Settings restored from XDG config (strict v1,
    // corrupt keeps defaults); dock/action routing
    // below. QSoundEffect sink + base .so audio
    // feed are U-66 pending: sink starts
    // Unavailable, requests counted, never faked.
    namespace uac = linkpoint::uiaudiocueconsumer;
    // Cycle 671: cue volume wraps the c668
    // consumer (zero level suppresses by volume,
    // never by touching mute/settings). Level
    // restored from its own strict v1 XDG key,
    // corrupt keeps the default; Settings-menu
    // slider below. QSoundEffect gain playback
    // is U-66 pending: counted, never faked.
    namespace uav = linkpoint::uiaudiocuevolume;
    uav::VolumeConsumer uiCueConsumer;
    if (const auto restored = uac::decodeSettings(
            settings.value(QString::fromUtf8(
                               uac::kSettingsKey))
                .toString()
                .toStdString()))
        uiCueConsumer.consumer.performer.settings =
            *restored;
    if (const auto restoredVolume = uav::decodeVolume(
            settings.value(QString::fromUtf8(
                               uav::kVolumeSettingsKey))
                .toString()
                .toStdString()))
        uiCueConsumer.setVolume(*restoredVolume);
    auto persistUiCueSettings = [&] {
        settings.setValue(
            QString::fromUtf8(uac::kSettingsKey),
            QString::fromStdString(uac::encodeSettings(
                uiCueConsumer.consumer.performer
                    .settings)));
    };
    auto persistUiCueVolume = [&] {
        settings.setValue(
            QString::fromUtf8(uav::kVolumeSettingsKey),
            QString::fromStdString(uav::encodeVolume(
                uiCueConsumer.committedPercent())));
    };

    // Cycle 669: group-snooze consumer (Apple
    // d03a3008 ungate). Account bind, group panel
    // and base .so group-chat feed are U-66
    // pending: constructed, not faked as live.
    namespace gsl = linkpoint::groupsnoozelifecycle;
    // Cycle 670: snooze lifecycle (expiry tick,
    // menu projection, atomic persist writer)
    // wraps the c669 consumer. QTimer wake, group
    // panel menu and XDG write are U-66 pending:
    // constructed, not faked as live.
    [[maybe_unused]] gsl::Lifecycle groupSnoozeLifecycle;

    linkpoint::SessionController session;

    QMainWindow window;
    window.setWindowTitle(linkpoint::lpTr(linkpoint::Strings::kShell,
                               "Linkpoint Viewer"));
    window.resize(1280, 800); // desktop default; user-resizable, remembered by Qt

    // Cycle 630 (typed-text single owner): title and
    // status bar are derived projections, defined ONCE
    // here. Status writers set a typed StatusNotice on
    // this owner; applyStatus() renders it through
    // lpTr at projection time, so a language change
    // re-derives it (previously the status string was
    // 5-writer untyped text and stayed in the old
    // language; the title derivation was duplicated in
    // the language handler).
    namespace ob = linkpoint::observable;
    auto applyTitle = [&] {
        const QString name = session.displayName();
        window.setWindowTitle(
            name.isEmpty()
                ? linkpoint::lpTr(linkpoint::Strings::kShell,
                                  "Linkpoint Viewer")
                : linkpoint::lpTr(linkpoint::Strings::kShell,
                                  "Linkpoint Viewer — %1")
                      .arg(name));
    };
    // c649: held-inventory notice key, projected by
    // the ONE applyStatus owner below (c630: exactly
    // one status writer in this file).
    QString inventoryNoticeKey;
    // c663: snapshot-renderer consumer notice key,
    // projected by the ONE applyStatus owner below.
    QString snapshotNoticeKey;
    // c653: connect-failure notice source key,
    // projected by the ONE applyStatus owner below.
    QString connectFailureKey;
    ob::StatusNotice statusNotice =
        ob::sessionStatusNotice(session.isLoggedIn(),
                                session.displayName()
                                    .toStdString());
    auto applyStatus = [&] {
        using K = ob::StatusNoticeKind;
        const QString arg =
            QString::fromStdString(statusNotice.arg);
        QString text;
        // Cycle 647: a visible recovery plan outranks
        // the typed status notice in the ONE status-bar
        // projection (c630 single-owner rule);
        // when it clears, the notice re-derives below.
        namespace sr = linkpoint::sessionrecovery;
        const sr::Snapshot snap{
            static_cast<sr::Phase>(session.recoveryPhase()),
            session.recoveryAttempts(),
            session.recoveryMaxRetries(),
            session.recoveryOnline(),
            session.recoveryCanRetry()};
        const sr::Presentation plan = sr::present(snap);
        if (plan.visible) {
            if (plan.sourceKey ==
                "session.recovery.waiting_network") {
                text = linkpoint::lpTr(
                    linkpoint::Strings::kShell,
                    "Waiting for network...");
            } else if (plan.showAttempt) {
                text = linkpoint::lpTr(
                           linkpoint::Strings::kShell,
                           "Reconnecting (attempt %1 of %2)...")
                           .arg(snap.attempts)
                           .arg(snap.maxRetries);
            } else if (plan.sourceKey ==
                       "session.recovered") {
                text = linkpoint::lpTr(
                    linkpoint::Strings::kShell,
                    "Reconnected");
            } else if (plan.sourceKey ==
                       "session.recovery.failed") {
                text = linkpoint::lpTr(
                    linkpoint::Strings::kShell,
                    "Reconnection failed");
            } else {
                text = linkpoint::lpTr(
                    linkpoint::Strings::kShell,
                    "Reconnecting...");
            }
        } else if (!connectFailureKey.isEmpty() &&
                   !linkpoint::connectfailurenotice::
                        sourceText(connectFailureKey
                                       .toStdString())
                            .empty()) {
            // c653 catalogue projection through the
            // one status owner (c630); recovery plan
            // above still outranks while visible.
            text = linkpoint::lpTr(
                linkpoint::Strings::kShell,
                linkpoint::connectfailurenotice::
                    sourceText(connectFailureKey
                                   .toStdString())
                        .data());
        } else if (!inventoryNoticeKey.isEmpty() &&
                   !linkpoint::inventoryverbconsumer::
                        sourceText(inventoryNoticeKey
                                       .toStdString())
                            .empty()) {
            // c649 catalogue projection through the
            // one status owner (c630).
            text = linkpoint::lpTr(
                linkpoint::Strings::kWorld,
                linkpoint::inventoryverbconsumer::
                    sourceText(inventoryNoticeKey
                                   .toStdString())
                        .data());
        } else if (!snapshotNoticeKey.isEmpty() &&
                   linkpoint::snapshotreadypayload::
                           sourceText(snapshotNoticeKey
                                          .toStdString())[0] !=
                       '\0') {
            // c663 catalogue projection through the
            // one status owner (c630).
            text = linkpoint::lpTr(
                linkpoint::Strings::kWorld,
                linkpoint::snapshotreadypayload::
                    sourceText(snapshotNoticeKey
                                   .toStdString()));
        } else switch (statusNotice.kind) {
            case K::SessionLoggedIn:
                text = linkpoint::lpTr(
                           linkpoint::Strings::kShell,
                           "Logged in as %1").arg(arg);
                break;
            case K::SessionLoggedOut:
                text = linkpoint::lpTr(
                    linkpoint::Strings::kShell, "Logged out");
                break;
            case K::Experimental:
                text = linkpoint::lpTr(
                           linkpoint::Strings::kSettings,
                           "Experimental Filament engine: %1")
                           .arg(statusNotice.flag
                                    ? linkpoint::lpTr(
                                          linkpoint::Strings::
                                              kSettings, "on")
                                    : linkpoint::lpTr(
                                          linkpoint::Strings::
                                              kSettings, "off"));
                break;
            case K::GraphicsUnavailable:
                text = linkpoint::lpTr(
                    linkpoint::Strings::kSettings,
                    "Graphics settings are not available yet.");
                break;
            case K::TeleportFailed: {
                // c632: inner text re-derived for the
                // ACTIVE language from the typed reason
                // code; unknown prose stays verbatim.
                namespace tf =
                    linkpoint::teleportfailure;
                tf::Classified c;
                c.message = statusNotice.arg;
                if (!statusNotice.teleportReasonCode
                         .empty())
                    c.reasonCode =
                        statusNotice
                            .teleportReasonCode;
                c.expectedUserError =
                    statusNotice.teleportExpected;
                const std::string activeTag =
                    linkpoint::languagepicker::
                        resolveActive(
                            selectedTag.toStdString(),
                            systemTag.toStdString())
                            .tag;
                text = linkpoint::lpTr(
                           linkpoint::Strings::kWorld,
                           "Teleport failed: %1")
                           .arg(QString::fromStdString(
                               tf::localizedMessage(
                                   c, activeTag)));
                break;
            }
            case K::ProfileNotice: {
                // c631: typed profile state re-derived
                // here in the social domain; empty name
                // -> localized Resident (c626), reason
                // via its existing source string.
                const QString name = QString::fromStdString(
                    ob::profileNoticeDisplayName(
                        statusNotice.arg,
                        linkpoint::lpTr(
                            linkpoint::Strings::kSocial,
                            "Resident")
                            .toStdString()));
                const char* reasonKey =
                    ob::profileNoticeReasonSourceKey(
                        statusNotice.profileReason);
                text = reasonKey[0] == '\0'
                    ? name
                    : linkpoint::lpTr(
                          linkpoint::Strings::kSocial,
                          "%1: %2")
                          .arg(name, linkpoint::lpTr(
                              linkpoint::Strings::kSocial,
                              reasonKey));
                break;
            }
        }
        window.statusBar()->showMessage(text);
    };
    auto setStatusNotice = [&](ob::StatusNotice notice) {
        if (statusNotice == notice) return;
        statusNotice = notice;
        applyStatus();
    };
    applyStatus();

    // #167 world tools dock: no caps, probe pending (U-66 —
    // base .so absent), so every destructive verb renders
    // its honest Pending state, never enabled on faith.
    auto* worldTools = new linkpoint::WorldToolsPanel(&window);
    auto* worldDock = new QDockWidget(&window);
    worldDock->setObjectName(QStringLiteral("world_tools_dock"));
    worldDock->setWindowTitle(
        linkpoint::lpTr(linkpoint::Strings::kWorld, "World tools"));
    worldDock->setWidget(worldTools);
    window.addDockWidget(Qt::RightDockWidgetArea, worldDock);

    // Cycle 639 friends dock: consumes the c638 stacked-
    // header / panel-width-scroll plan. Probe-pending with
    // no entries until the base .so session feed exists
    // (U-66) — actions disabled, never fake-live.
    auto* friends = new linkpoint::FriendsPanel(&window);
    auto* friendsDock = new QDockWidget(&window);
    friendsDock->setObjectName(QStringLiteral("friends_dock"));
    friendsDock->setWindowTitle(
        linkpoint::lpTr(linkpoint::Strings::kSocial, "Friends"));
    friendsDock->setWidget(friends);
    window.addDockWidget(Qt::RightDockWidgetArea, friendsDock);
    window.tabifyDockWidget(worldDock, friendsDock);

    // Cycle 660 (c659 consumer): collapsed-docked-pane
    // reopen chip. The c659 policy was contract-only;
    // this wires it to the two real docks. Label/a11y
    // name the dock title the user saw ("Friends" /
    // "World tools"), not the canonical pane label.
    // Tab-hidden and window-hidden visibility losses
    // are not collapses; reopening via the View menu
    // clears the retained pane. No zen owner exists in
    // this shell yet, so zen is fed false explicitly.
    namespace dr = linkpoint::dockedpanereopen;
    namespace drc = linkpoint::dockedpanereopenconsumer;
    namespace drl = linkpoint::dockedpanereopenlifecycle;
    dr::State reopenState;
    // Cycle 661 lifecycle: MRU collapse stack (both
    // docks collapsed keeps both), persisted to XDG
    // config via QSettings; restored below once the
    // docks exist. Guard stops restore hides from
    // re-entering collapse classification.
    drl::Stack reopenStack;
    bool restoringReopen = false;
    auto persistReopenStack = [&] {
        settings.setValue(
            QString::fromUtf8(drl::kSettingsKey),
            QString::fromStdString(
                drl::encodeStack(reopenStack)));
    };
    auto* reopenToolBar = new QToolBar(&window);
    reopenToolBar->setObjectName(
        QString::fromUtf8(drc::kToolbarObjectName));
    reopenToolBar->setMovable(false);
    window.addToolBar(Qt::TopToolBarArea, reopenToolBar);
    QAction* reopenAction =
        reopenToolBar->addAction(QString());
    reopenAction->setObjectName(
        QString::fromUtf8(dr::kIdentifier));
    reopenAction->setVisible(false);
    reopenAction->setEnabled(false);
    reopenAction->setShortcut(
        QKeySequence(QString::fromUtf8(drl::kShortcut)));
    reopenToolBar->setVisible(false);
    auto* reopenButton = qobject_cast<QToolButton*>(
        reopenToolBar->widgetForAction(reopenAction));
    if (reopenButton) {
        reopenButton->setMinimumHeight(dr::kMinTargetPx);
        reopenButton->setFocusPolicy(Qt::StrongFocus);
    }
    auto dockForPane = [&](dr::Pane pane) -> QDockWidget* {
        if (pane == dr::Pane::Objects) return worldDock;
        if (pane == dr::Pane::People) return friendsDock;
        return nullptr;
    };
    drc::ConsumerPresentation lastReopen;
    drl::ChromePlan lastChrome;
    auto projectReopen = [&](bool forceRelocalize) {
        reopenState.facts.collapsedPane = reopenStack.top();
        bool anyDocked = !worldDock->isFloating() ||
                         !friendsDock->isFloating();
        bool collapsedFloating = false;
        if (reopenState.facts.collapsedPane) {
            QDockWidget* dock = dockForPane(
                *reopenState.facts.collapsedPane);
            collapsedFloating = dock && dock->isFloating();
        }
        reopenState.facts = drc::deriveFacts(
            false, reopenState.facts.collapsedPane,
            collapsedFloating, anyDocked,
            reopenAction != nullptr);
        const auto pres =
            drc::presentConsumer(reopenState.facts);
        const auto notify = drc::notifyPlanConsumer(
            lastReopen, pres, forceRelocalize);
        if (notify.visibility || forceRelocalize)
            reopenAction->setVisible(pres.visible);
        if (pres.visible && notify.label)
            reopenAction->setText(linkpoint::lpTr(
                pres.domain, pres.labelKey.c_str()));
        if (pres.visible && notify.accessibility &&
            reopenButton)
            reopenButton->setAccessibleName(
                linkpoint::lpTr(
                    linkpoint::Strings::kShell,
                    pres.accessibilityKey.c_str())
                    .arg(linkpoint::lpTr(
                        pres.domain,
                        pres.labelKey.c_str())));
        if (!pres.visible) {
            reopenAction->setText(QString());
            if (reopenButton)
                reopenButton->setAccessibleName(QString());
        }
        const auto chrome = drl::chromePlan(pres.visible);
        const auto chromeNotify =
            drl::chromeNotify(lastChrome, chrome);
        if (chromeNotify.toolbar)
            reopenToolBar->setVisible(chrome.toolbarVisible);
        if (chromeNotify.enabled)
            reopenAction->setEnabled(chrome.actionEnabled);
        lastChrome = chrome;
        lastReopen = pres;
    };
    QObject::connect(
        reopenAction, &QAction::triggered, &window, [&] {
            bool dockVisible = false;
            if (reopenState.facts.collapsedPane) {
                QDockWidget* dock = dockForPane(
                    *reopenState.facts.collapsedPane);
                dockVisible = dock && dock->isVisible();
            }
            reopenState.facts.collapsedPane =
                reopenStack.top();
            const auto plan =
                drc::planActivation(reopenState, dockVisible);
            if (plan.effect != drc::ActivationEffect::NoOp &&
                plan.pane) {
                // Reveal the next collapsed pane, if any;
                // focus stays in the reopened dock.
                reopenStack.clear(*plan.pane);
                persistReopenStack();
            }
            if (plan.effect ==
                    drc::ActivationEffect::ReopenAndFocus &&
                plan.pane) {
                if (QDockWidget* dock = dockForPane(*plan.pane)) {
                    dock->show();
                    dock->raise();
                    if (dock->widget())
                        dock->widget()->setFocus(
                            Qt::OtherFocusReason);
                    else
                        dock->setFocus(Qt::OtherFocusReason);
                }
            }
            projectReopen(false);
        });
    auto wireReopenDock = [&](QDockWidget* dock,
                              dr::Pane pane) {
        QObject::connect(
            dock, &QDockWidget::visibilityChanged, &window,
            [&, dock, pane](bool visible) {
                bool tabSiblingVisible = false;
                for (QDockWidget* sibling :
                     window.tabifiedDockWidgets(dock))
                    if (sibling->isVisible())
                        tabSiblingVisible = true;
                if (restoringReopen) return;
                const bool isRetained =
                    reopenStack.contains(pane);
                const auto effect = drc::classifyVisibility(
                    visible, window.isVisible(),
                    tabSiblingVisible, isRetained);
                if (effect ==
                    drc::VisibilityEffect::RetainCollapsed) {
                    reopenStack.collapse(pane);
                    persistReopenStack();
                } else if (effect ==
                           drc::VisibilityEffect::ClearRetained) {
                    reopenStack.clear(pane);
                    persistReopenStack();
                }
                projectReopen(false);
            });
        QObject::connect(
            dock, &QDockWidget::topLevelChanged, &window,
            [&](bool) { projectReopen(false); });
    };
    wireReopenDock(worldDock, dr::Pane::Objects);
    wireReopenDock(friendsDock, dr::Pane::People);
    {
        const auto decoded = drl::decodeStack(
            settings.value(QString::fromUtf8(
                               drl::kSettingsKey))
                .toString()
                .toStdString());
        if (decoded.ok) {
            const auto restore = drl::planRestore(
                decoded.stack, !friendsDock->isFloating(),
                !worldDock->isFloating());
            reopenStack = restore.stack;
            restoringReopen = true;
            for (dr::Pane pane : restore.hideDocks)
                if (QDockWidget* dock = dockForPane(pane))
                    dock->hide();
            restoringReopen = false;
            if (restore.dropped > 0) persistReopenStack();
        }
    }
    projectReopen(false);

    // Cycle 668: dock visibility owns the drawer
    // cue (close button / View toggle / reopen chip
    // funnel through it; exactly once, no tap
    // double). Gates seeded from the reopen stack
    // so restore hides never cue; tab-hidden /
    // window-hidden losses are churn, not closes.
    uiCueConsumer.seedSurface(
        uac::Surface::WorldTools,
        !reopenStack.contains(dr::Pane::Objects));
    uiCueConsumer.seedSurface(
        uac::Surface::Friends,
        !reopenStack.contains(dr::Pane::People));
    auto wireUiCueDock = [&](QDockWidget* dock,
                             uac::Surface surface) {
        QObject::connect(
            dock, &QDockWidget::visibilityChanged,
            &window, [&, dock, surface](bool visible) {
                bool tabSiblingVisible = false;
                for (QDockWidget* sibling :
                     window.tabifiedDockWidgets(dock))
                    if (sibling->isVisible())
                        tabSiblingVisible = true;
                const bool churn =
                    !visible &&
                    (!window.isVisible() ||
                     tabSiblingVisible);
                uiCueConsumer.routeVisibility(
                    surface, visible,
                    uac::Origin::User, churn);
            });
    };
    wireUiCueDock(worldDock, uac::Surface::WorldTools);
    wireUiCueDock(friendsDock, uac::Surface::Friends);
    QObject::connect(
        reopenAction, &QAction::triggered, &window,
        [&] { uiCueConsumer.routeSurfaceAction(); });

    // Cycle 614 (#216 staged viewport) + cycle 617
    // (observable host): one ViewportHostWidget as the
    // central widget, the ONE owner of the experimental
    // opt-in / session / surface state. No Filament Vulkan
    // surface or base .so exists yet (U-66), so the host
    // honestly shows the unavailable state naming the
    // selected engine instead of a blank window. The
    // persisted opt-in seeds the widget once; after that
    // the Settings action writes the property and
    // persistence reads its NOTIFY (no second copy).
    namespace vs = linkpoint::viewportstaged;
    namespace ra = linkpoint::renderattempt;
    // Cycle 640 (#856): a leftover render-attempt
    // marker means the previous Filament Vulkan
    // start never finished (native crash / process
    // death). Revert the persisted opt-in to the
    // proven engine instead of crash-looping on
    // every launch; the user may re-enable it
    // manually. Any leftover marker clears once.
    const auto startupPlan = ra::planStartup(
        settings.value(QString::fromUtf8(ra::kMarkerKey))
            .toString().toStdString(),
        settings.value(QString::fromUtf8(vs::kOptInKey),
                       vs::kOptInDefault).toBool(),
        ra::Tier::Full);
    // Cycle 641 (#856 synchronous-commit intent,
    // Qt translation): ANY startup mutation syncs
    // exactly once -- c640 synced only on revert,
    // so a stale/malformed marker clear could be
    // lost to a crash and resurrect (a stale valid
    // marker after re-enabling would then falsely
    // auto-revert). Clean launch writes nothing.
    namespace rd = linkpoint::renderdurability;
    const auto startupDurable = rd::planStartupDurable(
        settings.value(QString::fromUtf8(ra::kMarkerKey))
            .toString().toStdString(),
        settings.value(QString::fromUtf8(vs::kOptInKey),
                       vs::kOptInDefault).toBool(),
        ra::Tier::Full);
    if (startupDurable.clearMarker)
        settings.remove(QString::fromUtf8(ra::kMarkerKey));
    if (startupDurable.writeOptIn)
        settings.setValue(QString::fromUtf8(vs::kOptInKey),
                          startupDurable.optInValue);
    if (startupDurable.sync) {
        settings.sync();
        if (settings.status() != QSettings::NoError)
            qWarning("Linkpoint: render-attempt "
                     "recovery not durable (QSettings "
                     "status %d); proven engine this "
                     "launch, re-derived next launch",
                     static_cast<int>(settings.status()));
    }
    auto* viewportHost =
        new linkpoint::ViewportHostWidget(&window);
    viewportHost->setExperimentalOptIn(
        startupPlan.optInAfter);
    window.setCentralWidget(viewportHost);
    if (startupPlan.recover)
        setStatusNotice(
            {ob::StatusNoticeKind::Experimental, "", false});

    // Cycle 621: logout was dead code -- no trigger
    // anywhere called SessionController::logout(), so
    // the promised return-to-login path was unreachable.
    // Session menu (desktop mouse+keyboard parameters):
    // enabled whenever there is a session to end or an
    // attempt to cancel (c620), bound in refresh below.
    QMenu* sessionMenu = window.menuBar()->addMenu(
        linkpoint::lpTr(linkpoint::Strings::kShell,
                        "Session"));
    QAction* logoutAction = sessionMenu->addAction(
        linkpoint::lpTr(linkpoint::Strings::kShell,
                        "Log out"));
    logoutAction->setObjectName(
        QStringLiteral("session_logout"));
    logoutAction->setEnabled(session.isLoggedIn() ||
                             session.isBusy());
    QObject::connect(logoutAction, &QAction::triggered,
                     &session,
                     &linkpoint::SessionController::logout);
    // Cycle 647 (base #33): manual recovery retry in
    // the Session menu (desktop mouse+keyboard), enabled
    // only Failed+canRetry (D-C647-3/4); the base verb
    // consuming recoveryRetryRequested is U-66 pending,
    // so triggering never fakes a reconnect.
    QAction* retryRecoveryAction =
        sessionMenu->addAction(linkpoint::lpTr(
            linkpoint::Strings::kShell, "Retry reconnect"));
    retryRecoveryAction->setObjectName(
        QStringLiteral("session_retry_reconnect"));
    retryRecoveryAction->setEnabled(false);
    QObject::connect(
        retryRecoveryAction, &QAction::triggered, &session,
        &linkpoint::SessionController::retryRecovery);
    // Non-modal status-bar projection of the recovery
    // plan: never steals focus, re-derived from owner
    // state on every NOTIFY and on language change.
    auto projectRecovery = [&] {
        namespace sr = linkpoint::sessionrecovery;
        const sr::Snapshot snap{
            static_cast<sr::Phase>(session.recoveryPhase()),
            session.recoveryAttempts(),
            session.recoveryMaxRetries(),
            session.recoveryOnline(),
            session.recoveryCanRetry()};
        // c653 D-C653-3: same verdict as the typed
        // notice (Retry iff canRetry). c654 D-C654-4:
        // disabled while a retry token is pending, so
        // a double-click cannot issue a duplicate.
        retryRecoveryAction->setEnabled(
            sr::retryAllowed(snap) &&
            session.connectFailureRetryVisible() &&
            !session.reconnectRetryPending() &&
            !session.reconnectRetryBlocked() &&
            !session.reconnectRetryBudgetExhausted());
        applyStatus();
    };
    QObject::connect(
        &session,
        &linkpoint::SessionController::recoveryPhaseChanged,
        &window, [&](int) { projectRecovery(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            recoveryAttemptsChanged,
        &window, [&](int) { projectRecovery(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            recoveryMaxRetriesChanged,
        &window, [&](int) { projectRecovery(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::recoveryOnlineChanged,
        &window, [&](bool) { projectRecovery(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            recoveryCanRetryChanged,
        &window, [&](bool) { projectRecovery(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            reconnectRetryPendingChanged,
        &window, [&](bool) { projectRecovery(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            reconnectRetryBlockedChanged,
        &window, [&](bool) { projectRecovery(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            reconnectRetryBudgetExhaustedChanged,
        &window, [&](bool) { projectRecovery(); });

    // Cycle 649 (Qt consumer of c648 gate): Inventory
    // menu inline confirm/discard for held verbs
    // awaiting the user (desktop parameters, never a
    // modal). Capability is absent until the base
    // .so verb export is probed (U-66), so no submit
    // action is offered on faith; notices project
    // catalogue source text in the status bar.
    QMenu* inventoryMenu = window.menuBar()->addMenu(
        linkpoint::lpTr(linkpoint::Strings::kWorld,
                        "Inventory"));
    QAction* confirmHeldAction =
        inventoryMenu->addAction(linkpoint::lpTr(
            linkpoint::Strings::kWorld,
            "Confirm held inventory action"));
    confirmHeldAction->setObjectName(
        QStringLiteral("inventory_confirm_held"));
    confirmHeldAction->setEnabled(false);
    QObject::connect(
        confirmHeldAction, &QAction::triggered, &session,
        &linkpoint::SessionController::
            confirmHeldInventoryVerb);
    QAction* discardHeldAction =
        inventoryMenu->addAction(linkpoint::lpTr(
            linkpoint::Strings::kWorld,
            "Discard held inventory action"));
    discardHeldAction->setObjectName(
        QStringLiteral("inventory_discard_held"));
    discardHeldAction->setEnabled(false);
    QObject::connect(
        discardHeldAction, &QAction::triggered, &session,
        &linkpoint::SessionController::
            discardHeldInventoryVerb);
    auto projectHeldInventory = [&] {
        const bool awaiting =
            session.inventoryVerbAwaitingUser();
        confirmHeldAction->setEnabled(awaiting);
        discardHeldAction->setEnabled(awaiting);
        // c650 D-C650-3: name what confirm will fire
        // (verb label + target), never blind.
        if (awaiting &&
            session.heldInventoryVerb() >= 0) {
            const QString label = linkpoint::lpTr(
                linkpoint::Strings::kWorld,
                linkpoint::inventoryverbconsumer::
                    verbLabel(static_cast<
                        linkpoint::inventoryverb::Verb>(
                        session.heldInventoryVerb()))
                        .data());
            confirmHeldAction->setText(
                linkpoint::lpTr(
                    linkpoint::Strings::kWorld,
                    "Confirm held inventory action: "
                    "%1 (%2)")
                    .arg(label,
                         session.heldInventoryTarget()));
        } else {
            confirmHeldAction->setText(linkpoint::lpTr(
                linkpoint::Strings::kWorld,
                "Confirm held inventory action"));
        }
    };
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            inventoryVerbAwaitingUserChanged,
        &window, [&](bool) { projectHeldInventory(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            heldInventoryVerbChanged,
        &window, [&](int) { projectHeldInventory(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            heldInventoryTargetChanged,
        &window,
        [&](const QString&) { projectHeldInventory(); });
    // c650 D-C650-4: dispatch/discard clear the stale
    // typed notice the intent carried.
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            inventoryVerbDispatchRequested,
        &window, [&](int, const QString&) {
            inventoryNoticeKey.clear();
            applyStatus();
        });
    QObject::connect(discardHeldAction,
                     &QAction::triggered, &window, [&] {
                         inventoryNoticeKey.clear();
                         applyStatus();
                     });
    QObject::connect(
        &session,
        &linkpoint::SessionController::inventoryVerbNotice,
        &window,
        [&](int, int, int, const QString& sourceKey) {
            inventoryNoticeKey = sourceKey;
            applyStatus();
        });

    // Cycle 663 (c662 consumer): prepare an image for
    // asset upload. Content decides the route, never
    // the file name: an existing JP2/J2K codestream
    // bypasses decode+encode unchanged, a platform
    // image decodes via QImageReader, frames via
    // QPainter (top-left, c662 plan), encodes via
    // QImageWriter "jp2" at quality 88, and only a
    // SIZ-validated payload is retained as ready.
    // The base upload/quote verb is U-66 pending and
    // is NOT faked: ready means retained locally.
    namespace src663 =
        linkpoint::snapshotrendererconsumer;
    namespace sr663 = linkpoint::snapshotrenderer;
    src663::Consumer snapshotConsumer;
    namespace srp664 = linkpoint::snapshotreadypayload;
    srp664::Lifecycle snapshotLifecycle;
    // Cycle 666: flexi-prim renderer consumer (owns
    // the c665 step gate) for the single desktop
    // viewport. The base scene feed that drives it
    // per prim is U-66 pending; constructed, not
    // faked as live.
    [[maybe_unused]] linkpoint::flexibleprimconsumer::Consumer flexiConsumer;
    // Cycle 667 performer is owned by the cycle-668
    // uiCueConsumer constructed above.
    QAction* prepareImageAction =
        inventoryMenu->addAction(linkpoint::lpTr(
            linkpoint::Strings::kWorld,
            "Prepare image for upload..."));
    prepareImageAction->setObjectName(QString::fromUtf8(
        src663::kActionObjectName));
    prepareImageAction->setShortcut(QKeySequence(
        QString::fromUtf8(src663::kShortcut)));
    QAction* savePreparedAction =
        inventoryMenu->addAction(linkpoint::lpTr(
            linkpoint::Strings::kWorld,
            "Save prepared image..."));
    savePreparedAction->setObjectName(QString::fromUtf8(
        srp664::kSaveActionObjectName));
    savePreparedAction->setShortcut(QKeySequence(
        QString::fromUtf8(srp664::kSaveShortcut)));
    QAction* discardPreparedAction =
        inventoryMenu->addAction(linkpoint::lpTr(
            linkpoint::Strings::kWorld,
            "Discard prepared image"));
    discardPreparedAction->setObjectName(QString::fromUtf8(
        srp664::kDiscardActionObjectName));
    auto projectSnapshotConsumer = [&] {
        prepareImageAction->setEnabled(
            snapshotConsumer.actionEnabled());
        const bool readyActions =
            snapshotLifecycle.actionsEnabled(
                snapshotConsumer);
        savePreparedAction->setEnabled(readyActions);
        discardPreparedAction->setEnabled(readyActions);
        snapshotNoticeKey = QString::fromStdString(
            snapshotLifecycle.statusKey(
                snapshotConsumer));
        applyStatus();
    };
    // Cycle 664: save the validated codestream out /
    // discard it. Neither consumes-or-fakes the U-66
    // upload verb; IO failure retains the payload.
    QObject::connect(
        savePreparedAction, &QAction::triggered, &window,
        [&] {
            const auto descriptor =
                srp664::describe(snapshotConsumer);
            if (!descriptor) {
                snapshotLifecycle.recordSaveOutcome(
                    srp664::SaveVerdict::NoReadyPayload,
                    false);
                projectSnapshotConsumer();
                return;
            }
            const QString suggested =
                QStandardPaths::writableLocation(
                    QStandardPaths::PicturesLocation) +
                "/" +
                QString::fromStdString(
                    srp664::suggestedFileName(
                        *descriptor));
            const QString path =
                QFileDialog::getSaveFileName(
                    &window,
                    linkpoint::lpTr(
                        linkpoint::Strings::kWorld,
                        "Save prepared image"),
                    suggested,
                    linkpoint::lpTr(
                        linkpoint::Strings::kWorld,
                        "JPEG 2000 codestream (*.j2c)"));
            const srp664::SaveVerdict verdict =
                srp664::classifySave(
                    snapshotConsumer,
                    path.toStdString());
            bool written = false;
            if (verdict ==
                srp664::SaveVerdict::ReadyToWrite) {
                QFile out(path);
                const auto& payload =
                    snapshotConsumer.terminal()->payload;
                written =
                    out.open(QIODevice::WriteOnly |
                             QIODevice::Truncate) &&
                    out.write(
                        reinterpret_cast<const char*>(
                            payload.data()),
                        static_cast<qint64>(
                            payload.size())) ==
                        static_cast<qint64>(
                            payload.size());
            }
            snapshotLifecycle.recordSaveOutcome(
                verdict, written);
            projectSnapshotConsumer();
        });
    QObject::connect(
        discardPreparedAction, &QAction::triggered,
        &window, [&] {
            snapshotLifecycle.discard(snapshotConsumer);
            projectSnapshotConsumer();
        });
    QObject::connect(
        prepareImageAction, &QAction::triggered, &window,
        [&] {
            const QString path =
                QFileDialog::getOpenFileName(
                    &window,
                    linkpoint::lpTr(
                        linkpoint::Strings::kWorld,
                        "Prepare image for upload"),
                    QStandardPaths::writableLocation(
                        QStandardPaths::PicturesLocation),
                    linkpoint::lpTr(
                        linkpoint::Strings::kWorld,
                        "Images (*.png *.jpg *.jpeg "
                        "*.jp2 *.j2c *.bmp *.webp);;"
                        "All files (*)"));
            if (path.isEmpty()) return;
            snapshotLifecycle.onPrepareAttempt();
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) {
                snapshotConsumer.beginInvalid({});
                projectSnapshotConsumer();
                return;
            }
            if (file.size() >
                static_cast<qint64>(
                    src663::kMaxInputBytes)) {
                snapshotConsumer.beginOversize();
                projectSnapshotConsumer();
                return;
            }
            const QByteArray raw = file.readAll();
            const std::vector<uint8_t> bytes(
                raw.begin(), raw.end());
            QBuffer probe;
            probe.setData(raw);
            probe.open(QIODevice::ReadOnly);
            QImageReader reader(&probe);
            const sr663::DecodeVerdict route =
                sr663::decodePlan(bytes, reader.canRead());
            if (route == sr663::DecodeVerdict::
                             UseExistingCodestream) {
                if (snapshotConsumer.beginExisting(
                        bytes) ==
                    src663::BeginVerdict::Started)
                    snapshotConsumer.completeExisting(
                        snapshotConsumer.activeToken());
                projectSnapshotConsumer();
                return;
            }
            if (route == sr663::DecodeVerdict::
                             InvalidImagePayload) {
                snapshotConsumer.beginInvalid(bytes);
                projectSnapshotConsumer();
                return;
            }
            QBuffer decodeBuffer;
            decodeBuffer.setData(raw);
            decodeBuffer.open(QIODevice::ReadOnly);
            QImageReader decoder(&decodeBuffer);
            const QImage image = decoder.read();
            if (image.isNull()) {
                snapshotConsumer.beginInvalid(bytes);
                projectSnapshotConsumer();
                return;
            }
            const double dpr = image.devicePixelRatio();
            const auto dims = sr663::pixelDimensions(
                {{image.width(), image.height(),
                  dpr > 0 ? image.width() / dpr : 0.0,
                  dpr > 0 ? image.height() / dpr : 0.0}});
            if (!dims) {
                snapshotConsumer.beginInvalid(bytes);
                projectSnapshotConsumer();
                return;
            }
            const bool encoderAvailable =
                QImageWriter::supportedImageFormats()
                    .contains("jp2");
            if (snapshotConsumer.beginPlatform(
                    *dims,
                    linkpoint::snap::Resolution::Native,
                    linkpoint::snap::Framing::Crop,
                    encoderAvailable) !=
                src663::BeginVerdict::Started) {
                projectSnapshotConsumer();
                return;
            }
            const uint64_t token =
                snapshotConsumer.activeToken();
            const auto plan =
                snapshotConsumer.activePlan();
            QImage target(plan->upload.w, plan->upload.h,
                          QImage::Format_ARGB32);
            target.fill(plan->blackFill ? Qt::black
                                        : Qt::transparent);
            QPainter painter(&target);
            painter.drawImage(
                QRect(plan->destRect.left,
                      plan->destRect.top,
                      plan->destRect.w,
                      plan->destRect.h),
                image,
                QRect(plan->sourceRect.left,
                      plan->sourceRect.top,
                      plan->sourceRect.w,
                      plan->sourceRect.h));
            painter.end();
            QBuffer out;
            out.open(QIODevice::WriteOnly);
            QImageWriter writer(&out, "jp2");
            writer.setQuality(plan->qualityPercent);
            std::vector<uint8_t> encoded;
            if (writer.write(target)) {
                const QByteArray written = out.data();
                const std::vector<uint8_t> writtenBytes(
                    written.begin(), written.end());
                // Qt's jp2 writer emits a JP2
                // container; the upload payload is
                // its codestream (c662 extraction).
                const auto codestream =
                    sr663::extractJ2kCodestream(
                        writtenBytes);
                if (codestream) encoded = *codestream;
            }
            snapshotConsumer.completeEncode(token,
                                            encoded);
            projectSnapshotConsumer();
        });

    projectSnapshotConsumer();

    QMenu* viewMenu = window.menuBar()->addMenu(
        linkpoint::lpTr(linkpoint::Strings::kShell, "View"));
    QAction* worldAction = worldDock->toggleViewAction();
    worldAction->setText(
        linkpoint::lpTr(linkpoint::Strings::kWorld, "World tools"));
    viewMenu->addAction(worldAction);
    QAction* friendsAction = friendsDock->toggleViewAction();
    friendsAction->setText(
        linkpoint::lpTr(linkpoint::Strings::kSocial, "Friends"));
    viewMenu->addAction(friendsAction);

    QMenu* settingsMenu = window.menuBar()->addMenu(
        linkpoint::lpTr(linkpoint::Strings::kSettings, "Settings"));
    QAction* languageAction = settingsMenu->addAction(
        linkpoint::lpTr(linkpoint::Strings::kSettings, "Language"));
    languageAction->setObjectName(QString::fromUtf8(
        linkpoint::languagepicker::changeObjectName()));
    QObject::connect(
        languageAction, &QAction::triggered, &window,
        [&] { uiCueConsumer.routePlainAction(); });
    QAction* experimentalAction = nullptr;
    QAction* muteAction = nullptr;
    QAction* uiSoundsAction = nullptr;
    QAction* interactionSoundsAction = nullptr;
    QObject::connect(languageAction, &QAction::triggered, &window,
                     [&] {
                         linkpoint::LanguageSettingsDialog dialog(
                             selectedTag, systemTag, &window);
                         QObject::connect(
                             &dialog,
                             &linkpoint::LanguageSettingsDialog::
                                 languageSelected,
                             &window, [&](const QString& tag) {
                                 selectedTag = tag;
                                 settings.setValue(
                                     linkpoint::languagepicker::
                                         prefKey(),
                                     tag);
                                 settings.setValue(
                                     linkpoint::languagepicker::
                                         legacyPrefKey(),
                                     tag);
                                 applyLanguage(tag);
                                 // Retitle + re-derive the
                                 // typed status notice in
                                 // the new language (c630;
                                 // c616 name preserved via
                                 // the one applyTitle).
                                 applyTitle();
                                 applyStatus();
                                 worldDock->setWindowTitle(linkpoint::lpTr(
                                     linkpoint::Strings::kWorld,
                                     "World tools"));
                                 // Cycle 621: menus/actions
                                 // receive no LanguageChange;
                                 // retitle them here or they
                                 // stay in the old language.
                                 sessionMenu->setTitle(linkpoint::lpTr(
                                     linkpoint::Strings::kShell,
                                     "Session"));
                                 logoutAction->setText(linkpoint::lpTr(
                                     linkpoint::Strings::kShell,
                                     "Log out"));
                                 retryRecoveryAction->setText(
                                     linkpoint::lpTr(
                                         linkpoint::Strings::kShell,
                                         "Retry reconnect"));
                                 projectRecovery();
                                 inventoryMenu->setTitle(linkpoint::lpTr(
                                     linkpoint::Strings::kWorld,
                                     "Inventory"));
                                 projectHeldInventory();
                                 discardHeldAction->setText(
                                     linkpoint::lpTr(
                                         linkpoint::Strings::kWorld,
                                         "Discard held inventory action"));
                                 prepareImageAction->setText(
                                     linkpoint::lpTr(
                                         linkpoint::Strings::kWorld,
                                         "Prepare image for upload..."));
                                 savePreparedAction->setText(
                                     linkpoint::lpTr(
                                         linkpoint::Strings::kWorld,
                                         "Save prepared image..."));
                                 discardPreparedAction->setText(
                                     linkpoint::lpTr(
                                         linkpoint::Strings::kWorld,
                                         "Discard prepared image"));
                                 viewMenu->setTitle(linkpoint::lpTr(
                                     linkpoint::Strings::kShell,
                                     "View"));
                                 worldAction->setText(linkpoint::lpTr(
                                     linkpoint::Strings::kWorld,
                                     "World tools"));
                                 friendsDock->setWindowTitle(
                                     linkpoint::lpTr(
                                         linkpoint::Strings::kSocial,
                                         "Friends"));
                                 friendsAction->setText(linkpoint::lpTr(
                                     linkpoint::Strings::kSocial,
                                     "Friends"));
                                 // c660: reopen chip label/a11y
                                 // re-derive in new language.
                                 projectReopen(true);
                                 settingsMenu->setTitle(linkpoint::lpTr(
                                     linkpoint::Strings::kSettings,
                                     "Settings"));
                                 languageAction->setText(linkpoint::lpTr(
                                     linkpoint::Strings::kSettings,
                                     "Language"));
                                 if (experimentalAction)
                                     experimentalAction->setText(
                                         linkpoint::lpTr(
                                             linkpoint::Strings::kSettings,
                                             "Experimental Filament engine"));
                                 if (muteAction)
                                     muteAction->setText(
                                         linkpoint::lpTr(
                                             linkpoint::Strings::kSettings,
                                             "Mute all audio"));
                                 if (uiSoundsAction)
                                     uiSoundsAction->setText(
                                         linkpoint::lpTr(
                                             linkpoint::Strings::kSettings,
                                             "UI sounds"));
                                 if (interactionSoundsAction)
                                     interactionSoundsAction
                                         ->setText(linkpoint::lpTr(
                                             linkpoint::Strings::kSettings,
                                             "UI interaction sounds"));
                             });
                         dialog.exec();
                     });

    // Cycle 614/617: experimental Filament engine opt-in.
    // The action is a writer/reader of the host property,
    // not a co-owner: toggled -> setExperimentalOptIn;
    // NOTIFY -> persist + status + action sync (guarded,
    // so the sync cannot loop).
    experimentalAction = settingsMenu->addAction(
        linkpoint::lpTr(linkpoint::Strings::kSettings,
                        "Experimental Filament engine"));
    experimentalAction->setCheckable(true);
    experimentalAction->setChecked(
        viewportHost->experimentalOptIn());
    experimentalAction->setObjectName(
        QStringLiteral("experimental_filament_engine"));
    QObject::connect(
        experimentalAction, &QAction::triggered,
        &window, [&](bool checked) {
            uiCueConsumer.routeToggle(checked, false);
        });

    // Cycle 668: audio cue settings actions. User
    // triggered(bool) only; projection setChecked
    // never cues. Interaction enabled iff
    // effectiveUiOn (c667).
    muteAction = settingsMenu->addAction(
        linkpoint::lpTr(linkpoint::Strings::kSettings,
                        "Mute all audio"));
    muteAction->setObjectName(
        QString::fromUtf8(uac::kMuteActionObjectName));
    muteAction->setCheckable(true);
    uiSoundsAction = settingsMenu->addAction(
        linkpoint::lpTr(linkpoint::Strings::kSettings,
                        "UI sounds"));
    uiSoundsAction->setObjectName(QString::fromUtf8(
        uac::kUiSoundsActionObjectName));
    uiSoundsAction->setCheckable(true);
    interactionSoundsAction = settingsMenu->addAction(
        linkpoint::lpTr(linkpoint::Strings::kSettings,
                        "UI interaction sounds"));
    interactionSoundsAction->setObjectName(
        QString::fromUtf8(
            uac::kInteractionActionObjectName));
    interactionSoundsAction->setCheckable(true);
    // Cycle 671: cue-volume slider. Drag follows
    // the thumb silently; release commits and
    // previews once (c671 D3). Projection sets
    // value/enabled without cueing.
    auto* cueVolumeSlider = new QSlider(
        Qt::Horizontal, settingsMenu);
    cueVolumeSlider->setObjectName(
        QString::fromUtf8(uav::kSliderObjectName));
    cueVolumeSlider->setRange(uav::kMinPercent,
                              uav::kMaxPercent);
    cueVolumeSlider->setSingleStep(uav::kStepPercent);
    cueVolumeSlider->setPageStep(uav::kStepPercent * 2);
    auto* cueVolumeAction =
        new QWidgetAction(settingsMenu);
    cueVolumeAction->setDefaultWidget(cueVolumeSlider);
    settingsMenu->addAction(cueVolumeAction);
    auto projectUiCueSettings = [&] {
        const auto& cueSettings =
            uiCueConsumer.consumer.performer.settings;
        muteAction->setChecked(cueSettings.masterMuted);
        uiSoundsAction->setChecked(
            cueSettings.uiSoundsOn);
        interactionSoundsAction->setChecked(
            cueSettings.uiInteractionSoundsOn);
        interactionSoundsAction->setEnabled(
            uiCueConsumer.interactionSwitchEnabled());
        const auto sliderPlan = uiCueConsumer.slider();
        const QSignalBlocker blocker(cueVolumeSlider);
        cueVolumeSlider->setValue(sliderPlan.value);
        cueVolumeSlider->setEnabled(sliderPlan.enabled);
    };
    QObject::connect(
        muteAction, &QAction::triggered, &window,
        [&](bool checked) {
            uiCueConsumer.setMasterMuted(checked);
            persistUiCueSettings();
            projectUiCueSettings();
        });
    QObject::connect(
        uiSoundsAction, &QAction::triggered, &window,
        [&](bool checked) {
            uiCueConsumer.setUiSounds(checked);
            persistUiCueSettings();
            projectUiCueSettings();
        });
    QObject::connect(
        interactionSoundsAction, &QAction::triggered,
        &window, [&](bool checked) {
            uiCueConsumer.setInteractionSounds(checked);
            persistUiCueSettings();
            projectUiCueSettings();
        });
    QObject::connect(
        cueVolumeSlider, &QSlider::valueChanged,
        &window, [&](int value) {
            uiCueConsumer.dragVolume(value);
        });
    QObject::connect(
        cueVolumeSlider, &QSlider::sliderReleased,
        &window, [&] {
            uiCueConsumer.commitVolume();
            persistUiCueVolume();
            projectUiCueSettings();
        });
    projectUiCueSettings();
    QObject::connect(
        experimentalAction, &QAction::toggled, viewportHost,
        &linkpoint::ViewportHostWidget::setExperimentalOptIn);
    QObject::connect(
        viewportHost,
        &linkpoint::ViewportHostWidget::
            experimentalOptInChanged,
        &window, [&](bool enabled) {
            // c641: every toggle syncs, marker or
            // not -- c640 left the opt-in write
            // unsynced when no marker was present,
            // so the crash this marker guards
            // against could resurrect the old
            // opt-in. Switching off also clears
            // any in-flight marker, same sync.
            const auto toggleDurable =
                rd::planOptInToggle(
                    enabled,
                    settings.value(QString::fromUtf8(
                                       ra::kMarkerKey))
                        .toString().toStdString());
            settings.setValue(
                QString::fromUtf8(vs::kOptInKey),
                toggleDurable.optInValue);
            // c642 D-C642-4: never clear the marker
            // mid-flight -- that would unmark native
            // creation already in progress. The
            // gate defers the clear to resolve; the
            // opt-in value still persists + syncs.
            if (toggleDurable.clearMarker &&
                !viewportHost->renderAttemptInFlight())
                settings.remove(
                    QString::fromUtf8(ra::kMarkerKey));
            settings.sync();
            if (settings.status() != QSettings::NoError)
                qWarning("Linkpoint: experimental "
                         "opt-in toggle not durable "
                         "(QSettings status %d)",
                         static_cast<int>(
                             settings.status()));
            if (experimentalAction->isChecked() != enabled)
                experimentalAction->setChecked(enabled);
            setStatusNotice(
                {ob::StatusNoticeKind::Experimental, "",
                 enabled});
        });
    QObject::connect(
        viewportHost,
        &linkpoint::ViewportHostWidget::
            graphicsSettingsRequested,
        &window, [&] {
            setStatusNotice(
                {ob::StatusNoticeKind::
                     GraphicsUnavailable, "", false});
        });

    linkpoint::LoginDialog dialog(&window);
    dialog.setModal(false);

    // Cycle 616 (@Observable follow-through): the c615
    // Q_PROPERTYs are live-wired here. Title binds to
    // displayNameChanged and status/dock to
    // loggedInChanged -- previously nothing connected to
    // either NOTIFY and the title was a loginSucceeded
    // snapshot that went stale on logout, name change
    // and language swap.
    QObject::connect(
        &session,
        &linkpoint::SessionController::displayNameChanged,
        &window, [&](const QString&) { applyTitle(); });
    worldDock->setEnabled(session.isLoggedIn());
    viewportHost->setSessionActive(session.isLoggedIn());
    // Cycle 618: one refresh deriving every session-bound
    // projection from the controller's current state.
    // loggedInChanged alone missed a same-name account
    // switch / session renewal (neither loggedIn nor
    // displayName changes); agentIdChanged +
    // sessionEpochChanged (emitted last) close that hole.
    // Idempotent: multiple NOTIFYs per transition simply
    // re-derive the same projections.
    qint64 seenEpoch = session.sessionEpoch();
    auto refreshSessionUi = [&] {
        const bool loggedIn = session.isLoggedIn();
        // Cycle 621: session-scoped panel state resets
        // on every epoch change (login/logout/switch/
        // renewal) before any new feed -- never carried
        // across accounts. Idempotent within an epoch:
        // the several NOTIFYs per transition reset once.
        const bool epochChanged =
            session.sessionEpoch() != seenEpoch;
        if (epochChanged) {
            seenEpoch = session.sessionEpoch();
            worldTools->resetSessionState();
        }
        logoutAction->setEnabled(loggedIn ||
                                 session.isBusy());
        applyTitle();
        worldDock->setEnabled(loggedIn);
        viewportHost->setSessionActive(loggedIn);
        // c630: transient notices survive redundant
        // NOTIFYs; epoch change / session notice
        // re-derives from the controller owner.
        setStatusNotice(
            ob::statusNoticeAfterSessionRefresh(
                statusNotice, epochChanged, loggedIn,
                session.displayName().toStdString()));
    };
    QObject::connect(
        &session,
        &linkpoint::SessionController::loggedInChanged,
        &window, [&](bool) { refreshSessionUi(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::agentIdChanged,
        &window, [&](const QString&) { refreshSessionUi(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::sessionEpochChanged,
        &window, [&](qint64) { refreshSessionUi(); });

    QObject::connect(&dialog, &linkpoint::LoginDialog::loginRequested,
                     &session, &linkpoint::SessionController::login);
    // Cycle 620 (C.42 single owner): busy/loginError are
    // controller-owned observed state; the dialog is a
    // bound projection, re-derived from the owner's
    // latest value (restart replays latest only). The
    // three scattered reset handlers are gone -- the
    // owner resets on success/logout itself.
    auto projectAttempt = [&] {
        dialog.setBusy(session.isBusy());
        // c633: typed (code, message) projection --
        // known codes render canonical source (never
        // the raw token, re-localized by the dialog
        // on LanguageChange), unknown prose verbatim,
        // critical grid suffix preserved.
        const ob::LoginErrorState state{
            session.loginErrorCode().toStdString(),
            session.loginError().toStdString()};
        if (state.empty()) {
            dialog.clearError();
        } else {
            const auto d = ob::loginErrorDisplay(state);
            dialog.showLoginError(
                QString::fromStdString(d.source),
                QString::fromStdString(d.suffix),
                d.translateSource);
        }
    };
    QObject::connect(&session,
                     &linkpoint::SessionController::busyChanged,
                     &dialog, [&](bool) { projectAttempt(); });
    QObject::connect(
        &session, &linkpoint::SessionController::busyChanged,
        &window, [&](bool) {
            logoutAction->setEnabled(session.isLoggedIn() ||
                                     session.isBusy());
        });
    QObject::connect(&session,
                     &linkpoint::SessionController::loginErrorChanged,
                     &dialog,
                     [&](const QString&) { projectAttempt(); });
    QObject::connect(
        &session,
        &linkpoint::SessionController::loginErrorCodeChanged,
        &dialog, [&](const QString&) { projectAttempt(); });
    projectAttempt();  // seed from owner's latest
    // c653: typed connect-failure notice -> status
    // projection; kind None clears it. Sanitised
    // code rides the signal as data, never rendered
    // raw (catalogue source text only).
    QObject::connect(
        &session,
        &linkpoint::SessionController::
            connectFailureNotice,
        &window,
        [&](int kind, const QString& code,
            const QString& sourceKey, bool retryVisible,
            qint64 attempt) {
            Q_UNUSED(code);
            Q_UNUSED(retryVisible);
            Q_UNUSED(attempt);
            connectFailureKey =
                kind == 0 ? QString() : sourceKey;
            applyStatus();
        });
    QObject::connect(&session, &linkpoint::SessionController::loginFailed,
                     &dialog, [&](const QString& message, const QString& code) {
                         Q_UNUSED(message);  // c633: typed
                         Q_UNUSED(code);  // error via owner
                         dialog.clearPassword();
                     });
    QObject::connect(&session, &linkpoint::SessionController::loginSucceeded,
                     &dialog, [&](const linkpoint::SessionInfo& info) {
                         Q_UNUSED(info);  // title via property
                         dialog.clearPassword();
                         dialog.accept();
                         window.show();
                     });
    // Cycle 612: teleport failures surface in the status
    // bar as plain text -- no modal, keyboard focus is
    // never stolen; expected rejections (invalid_tport)
    // arrive already localized, raw token never shown.
    // autoReport rides the signal for the future Linux
    // bug reporter; nothing is filed yet (U-66).
    QObject::connect(
        &session,
        &linkpoint::SessionController::teleportFailureNotice,
        &window,
        [&](const QString& message, const QString& reasonCode,
            bool expectedUserError, bool autoReport) {
            // c632: nothing discarded -- reason/flags
            // are typed state in the owner (autoReport
            // still unfiled, U-66).
            setStatusNotice(ob::teleportStatusNotice(
                message.toStdString(),
                reasonCode.toStdString(),
                expectedUserError, autoReport));
        });
    // Cycle 613: profile target notices in status bar,
    // plain text, focus never stolen (U-66 pending).
    // Cycle 631: typed (name, id, state, reason) --
    // nothing discarded, nothing preformatted.
    QObject::connect(
        &session,
        &linkpoint::SessionController::residentProfileNotice,
        &window,
        [&](const QString& displayName,
            const QString& residentId, int loadState,
            int reasonKind) {
            setStatusNotice(ob::profileStatusNotice(
                displayName.toStdString(),
                residentId.toStdString(),
                static_cast<ob::ProfileNoticeState>(
                    loadState),
                static_cast<ob::ProfileNoticeReason>(
                    reasonKind)));
        });
    QObject::connect(&session, &linkpoint::SessionController::loggedOut,
                     &dialog, [&] {
                         // Title/status/busy/error already
                         // reset via the owner's NOTIFYs
                         // (c620: no stale error survives).
                         inventoryNoticeKey.clear();
                         applyStatus();
                         window.hide();
                         dialog.show();
                     });

    // The base version the shell was built against, for the About box
    // and for bug reports: lp_base_version() is the linked core.
    Q_UNUSED(lp_base_version());

    dialog.show();
    return app.exec();
}
