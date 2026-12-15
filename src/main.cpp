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
#include <QDockWidget>
#include <QLocale>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QTranslator>

#include "linkpoint_base.h"
#include "linkpoint_linux/LanguagePicker.h"
#include "linkpoint_linux/LanguageSettingsDialog.h"
#include "linkpoint_linux/LoginDialog.h"
#include "linkpoint_linux/SessionController.h"
#include "linkpoint_linux/Strings.h"
#include "linkpoint_linux/Version.h"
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

    linkpoint::SessionController session;

    QMainWindow window;
    window.setWindowTitle(linkpoint::lpTr(linkpoint::Strings::kShell,
                               "Linkpoint Viewer"));
    window.resize(1280, 800); // desktop default; user-resizable, remembered by Qt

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

    QMenu* viewMenu = window.menuBar()->addMenu(
        linkpoint::lpTr(linkpoint::Strings::kShell, "View"));
    QAction* worldAction = worldDock->toggleViewAction();
    worldAction->setText(
        linkpoint::lpTr(linkpoint::Strings::kWorld, "World tools"));
    viewMenu->addAction(worldAction);

    QMenu* settingsMenu = window.menuBar()->addMenu(
        linkpoint::lpTr(linkpoint::Strings::kSettings, "Settings"));
    QAction* languageAction = settingsMenu->addAction(
        linkpoint::lpTr(linkpoint::Strings::kSettings, "Language"));
    languageAction->setObjectName(QString::fromUtf8(
        linkpoint::languagepicker::changeObjectName()));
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
                                 window.setWindowTitle(linkpoint::lpTr(
                                     linkpoint::Strings::kShell,
                                     "Linkpoint Viewer"));
                                 worldDock->setWindowTitle(linkpoint::lpTr(
                                     linkpoint::Strings::kWorld,
                                     "World tools"));
                             });
                         dialog.exec();
                     });

    linkpoint::LoginDialog dialog(&window);
    dialog.setModal(false);

    QObject::connect(&dialog, &linkpoint::LoginDialog::loginRequested,
                     &session, &linkpoint::SessionController::login);
    QObject::connect(&session, &linkpoint::SessionController::loginFailed,
                     &dialog, [&](const QString& message, const QString& code) {
                         Q_UNUSED(code);
                         dialog.showError(message);
                     });
    QObject::connect(&session, &linkpoint::SessionController::loginSucceeded,
                     &dialog, [&](const linkpoint::SessionInfo& info) {
                         dialog.accept();
                         window.setWindowTitle(
                             linkpoint::lpTr(linkpoint::Strings::kShell,
                                  "Linkpoint Viewer — %1")
                                 .arg(info.displayName()));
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
            Q_UNUSED(reasonCode);
            Q_UNUSED(expectedUserError);
            Q_UNUSED(autoReport);
            window.statusBar()->showMessage(
                linkpoint::lpTr(linkpoint::Strings::kWorld,
                                "Teleport failed: %1")
                    .arg(message));
        });
    // Cycle 613: profile target notices in status bar,
    // plain text, focus never stolen (U-66 pending).
    QObject::connect(
        &session,
        &linkpoint::SessionController::residentProfileNotice,
        &window,
        [&](const QString& message, const QString& residentId,
            int loadState) {
            Q_UNUSED(residentId);
            Q_UNUSED(loadState);
            window.statusBar()->showMessage(message);
        });
    QObject::connect(&session, &linkpoint::SessionController::loggedOut,
                     &dialog, [&] {
                         window.hide();
                         dialog.show();
                     });

    // The base version the shell was built against, for the About box
    // and for bug reports: lp_base_version() is the linked core.
    Q_UNUSED(lp_base_version());

    dialog.show();
    return app.exec();
}
