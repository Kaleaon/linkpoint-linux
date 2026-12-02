/*
 * Linkpoint Viewer for Linux — login dialog.
 *
 * SPDX-License-Identifier: MIT
 *
 * Qt 6 Widgets login screen, mirroring the login milestone shipped on
 * Windows (linkpoint-pc) and live on Android: grid selection, avatar
 * name, password, login button, error display. Fields and rules follow
 * linkpoint-base LoginClient exactly (see include/linkpoint_base.h):
 * the name is one field ("First Last" — the base splits it, a lone
 * name becomes "Resident"), the password is hashed inside the base
 * ("$1$" + MD5; 16-char truncation only on Second Life servers).
 *
 * Linux parameters honoured here (see docs/LINUX-PARAMETERS.md):
 * resizable desktop window (no fixed phone form factor), full
 * keyboard navigation (Tab order, Enter submits, Esc closes),
 * mouse-driven; grid + last-used name remembered under XDG config
 * (~/.config/linkpoint/linkpoint.conf via QSettings), never in the
 * repo or beside the binary.
 */
#ifndef LINKPOINT_LINUX_LOGINDIALOG_H
#define LINKPOINT_LINUX_LOGINDIALOG_H

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

namespace linkpoint {

struct LoginForm {
    QString gridKey;       // one of LP_GRID_* (see linkpoint_base.h)
    QString gridLoginUrl;  // override; empty = built-in URL for the grid
    QString username;      // "First Last" as typed
    QString password;
    QString start;         // "last" | "home" | "uri:Region&x&y&z"
                           // (custom region / SLurl — cycle 74,
                           // docs/SLURL-PARAMETERS.md §2; the
                           // custom field is Qt-side follow-up)
};

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(QWidget* parent = nullptr);

    LoginForm form() const;
    void setBusy(bool busy);
    void showError(const QString& message);
    void clearError();

signals:
    void loginRequested(const LoginForm& form);

private:
    void buildUi();
    void loadRemembered();
    void saveRemembered() const;

    QComboBox* m_gridBox = nullptr;
    QLineEdit* m_nameEdit = nullptr;
    QLineEdit* m_passwordEdit = nullptr;
    QComboBox* m_startBox = nullptr;
    QLabel* m_errorLabel = nullptr;
    QPushButton* m_loginButton = nullptr;
};

} // namespace linkpoint

#endif // LINKPOINT_LINUX_LOGINDIALOG_H
