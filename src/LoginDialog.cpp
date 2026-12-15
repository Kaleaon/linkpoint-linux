/*
 * Linkpoint Viewer for Linux — login dialog implementation.
 *
 * SPDX-License-Identifier: MIT
 */
#include "linkpoint_linux/LoginDialog.h"

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

#include "linkpoint_base.h"
#include "linkpoint_linux/Strings.h"

namespace linkpoint {

namespace {
// Grid entries in the order the design lists them; the key is what the
// base sees, the label is what the resident sees. Local OpenSim is the
// development grid the sandbox verifies against.
struct GridEntry { const char* key; const char* label; };
constexpr GridEntry kGrids[] = {
    {LP_GRID_AGNI,   "Second Life (Main Grid)"},
    {LP_GRID_ADITI,  "Second Life Beta (Aditi)"},
    {LP_GRID_OSGRID, "OSgrid (OpenSim)"},
    {LP_GRID_KITELY, "Kitely (OpenSim)"},
    {LP_GRID_LOCAL,  "Local OpenSim (127.0.0.1:9000)"},
};
} // namespace

LoginDialog::LoginDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(lpTr(Strings::kShell, "Linkpoint — Log in"));
    // Desktop window: resizable, keyboard-first. No fixed phone size.
    setMinimumSize(420, 320);
    resize(480, 360);
    buildUi();
    loadRemembered();
}

void LoginDialog::buildUi() {
    auto* layout = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    m_gridBox = new QComboBox(this);
    for (const auto& g : kGrids)
        m_gridBox->addItem(QString::fromUtf8(g.label), QString::fromUtf8(g.key));
    // Catalogue strings (U-63): login.avatar_name, login.password,
    // screen.login. Shell-owned strings with no core key migrated
    // cycle 458 to the PR #115 shell domain context (lpTr kShell);
    // grid display names stay literal proper names.
    m_gridLabel = new QLabel(this);
    form->addRow(m_gridLabel, m_gridBox);

    m_nameEdit = new QLineEdit(this);
    m_nameLabel = new QLabel(this);
    form->addRow(m_nameLabel, m_nameEdit);

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordLabel = new QLabel(this);
    form->addRow(m_passwordLabel, m_passwordEdit);

    m_startBox = new QComboBox(this);
    m_startBox->addItem(QString(), "last");
    m_startBox->addItem(QString(), "home");
    m_startLabel = new QLabel(this);
    form->addRow(m_startLabel, m_startBox);

    layout->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setStyleSheet("color: #c0392b;");
    m_errorLabel->hide();
    layout->addWidget(m_errorLabel);

    // screen.login is the catalogue value for the login action
    // ("Login" en / "Connexion" fr / "ログイン" ja); the busy
    // "Logging in…" rides the shell domain context (cycle 458).
    m_loginButton = new QPushButton(this);
    m_loginButton->setDefault(true);
    layout->addWidget(m_loginButton);

    retranslate();
    // Tab order follows the form; Enter submits, Esc closes (QDialog
    // defaults). No touch-only affordances: this is a desktop window.
    setTabOrder(m_gridBox, m_nameEdit);
    setTabOrder(m_nameEdit, m_passwordEdit);
    setTabOrder(m_passwordEdit, m_startBox);
    setTabOrder(m_startBox, m_loginButton);

    connect(m_loginButton, &QPushButton::clicked, this, [this] {
        // busy/error are controller-owned (c620); this
        // dialog only projects them via main's binding.
        // Writing them here was the second owner.
        saveRemembered();
        emit loginRequested(form());
    });
    connect(m_passwordEdit, &QLineEdit::returnPressed,
            m_loginButton, &QPushButton::click);
}

LoginForm LoginDialog::form() const {
    LoginForm f;
    f.gridKey = m_gridBox->currentData().toString();
    // Local OpenSim override: the built-in URL for "local" is the
    // sandbox grid the mirror cycle verifies against.
    f.gridLoginUrl = (f.gridKey == LP_GRID_LOCAL)
        ? QString("http://127.0.0.1:9000/") : QString();
    f.username = m_nameEdit->text();
    f.password = m_passwordEdit->text();
    f.start = m_startBox->currentData().toString();
    return f;
}

void LoginDialog::setBusy(bool busy) {
    // Equality suppression (c616): same-value set is a
    // no-op -- no widget churn, no NOTIFY.
    if (m_busy == busy) return;
    m_busy = busy;
    m_loginButton->setEnabled(!busy);
    m_gridBox->setEnabled(!busy);
    m_nameEdit->setEnabled(!busy);
    m_passwordEdit->setEnabled(!busy);
    m_startBox->setEnabled(!busy);
    m_loginButton->setText(busy ? lpTr(Strings::kShell, "Logging in…")
                                : lpTr(Strings::kScreen, "Login"));
    emit busyChanged(busy);
}

void LoginDialog::showError(const QString& message) {
    showLoginError(message, QString(), false);
}

void LoginDialog::showLoginError(
        const QString& source, const QString& suffix,
        bool translateSource) {
    m_errorSource = source;
    m_errorSuffix = suffix;
    m_errorTranslate = translateSource;
    renderError();
    m_errorLabel->setVisible(
        !source.isEmpty() || !suffix.isEmpty());
    // No busy reset here (c620): busy is the
    // controller's, projected in -- error presentation
    // must not mask or mutate attempt state.
}

void LoginDialog::clearError() {
    // Clear the text too: hiding alone left a stale
    // message readable via the property/label.
    if (m_error.isEmpty() && m_errorSource.isEmpty())
        return;
    m_error.clear();
    m_errorSource.clear();  // c633 typed parts too
    m_errorSuffix.clear();
    m_errorTranslate = false;
    m_errorLabel->clear();
    m_errorLabel->hide();
    emit errorMessageChanged(QString());
}

void LoginDialog::renderError() {
    // c633: known-code source retranslates at render
    // time; unknown prose / grid suffix verbatim.
    const QString text =
        (m_errorTranslate
             ? lpTr(Strings::kLogin,
                    m_errorSource.toUtf8().constData())
             : m_errorSource) +
        m_errorSuffix;
    if (m_error != text) {
        m_error = text;
        m_errorLabel->setText(text);
        emit errorMessageChanged(text);
    }
}

void LoginDialog::clearPassword() { m_passwordEdit->clear(); }

void LoginDialog::retranslate() {
    // Cycle 621: re-derive every shell string in the
    // current language, preserving selections, entered
    // text, busy and error state exactly. Grid display
    // names are proper names and stay literal. c633:
    // a known-code error source re-derives here in
    // the new language; unknown grid prose verbatim.
    setWindowTitle(lpTr(Strings::kShell, "Linkpoint — Log in"));
    m_gridLabel->setText(lpTr(Strings::kShell, "Grid:"));
    m_nameLabel->setText(
        lpTr(Strings::kLogin, "Avatar Name") + ":");
    m_nameEdit->setPlaceholderText(
        lpTr(Strings::kShell, "First Last"));
    m_nameEdit->setToolTip(lpTr(Strings::kShell,
        "Your avatar name — \"First Last\", or one name "
        "(the last name becomes \"Resident\")"));
    m_passwordLabel->setText(
        lpTr(Strings::kLogin, "Password") + ":");
    m_passwordEdit->setPlaceholderText(
        lpTr(Strings::kLogin, "Password"));
    m_startLabel->setText(lpTr(Strings::kShell, "Start at:"));
    if (m_startBox->count() >= 2) {
        m_startBox->setItemText(
            0, lpTr(Strings::kShell, "Last location"));
        m_startBox->setItemText(
            1, lpTr(Strings::kShell, "Home"));
    }
    m_loginButton->setText(
        m_busy ? lpTr(Strings::kShell, "Logging in…")
               : lpTr(Strings::kScreen, "Login"));
    renderError();  // c633 re-localize known source
}

void LoginDialog::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange)
        retranslate();
    QDialog::changeEvent(event);
}

// Remembered state lives under XDG config (~/.config/linkpoint/…)
// via QSettings — never beside the binary, never in the repo. The
// password is NEVER remembered: it is typed every login.
void LoginDialog::loadRemembered() {
    QSettings settings("Linkpoint", "Linkpoint Viewer");
    const QString grid = settings.value("login/grid", LP_GRID_AGNI).toString();
    const int idx = m_gridBox->findData(grid);
    if (idx >= 0) m_gridBox->setCurrentIndex(idx);
    m_nameEdit->setText(settings.value("login/username").toString());
    const QString start = settings.value("login/start", "last").toString();
    const int sidx = m_startBox->findData(start);
    if (sidx >= 0) m_startBox->setCurrentIndex(sidx);
}

void LoginDialog::saveRemembered() const {
    QSettings settings("Linkpoint", "Linkpoint Viewer");
    settings.setValue("login/grid", m_gridBox->currentData().toString());
    settings.setValue("login/username", m_nameEdit->text());
    settings.setValue("login/start", m_startBox->currentData().toString());
}

} // namespace linkpoint
