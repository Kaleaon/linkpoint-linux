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
 */
#include <QApplication>
#include <QLocale>
#include <QMainWindow>
#include <QMessageBox>
#include <QTranslator>

#include "linkpoint_base.h"
#include "linkpoint_linux/LoginDialog.h"
#include "linkpoint_linux/SessionController.h"
#include "linkpoint_linux/Strings.h"
#include "linkpoint_linux/Version.h"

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

    // Strings catalogue (U-63 §8.1, D-U63-L6): compiled .qm files ship
    // beside the binary; load the one for the system locale, fall
    // back to the English literals when none is found — never blank,
    // never a startup failure. Interim resolver: QLocale::system().
    // The preference store + lp_language_resolve wiring (U-63 §8.2
    // picker) replaces this once the picker lands; the translator
    // install itself does not change.
    QTranslator translator;
    if (translator.load(QLocale::system(), "linkpoint", "_",
                        QCoreApplication::applicationDirPath()))
        app.installTranslator(&translator);

    linkpoint::SessionController session;

    QMainWindow window;
    window.setWindowTitle(lpTr(Strings::kShell, "Linkpoint Viewer"));
    window.resize(1280, 800); // desktop default; user-resizable, remembered by Qt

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
                             lpTr(Strings::kShell,
                                  "Linkpoint Viewer — %1")
                                 .arg(info.displayName()));
                         window.show();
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
