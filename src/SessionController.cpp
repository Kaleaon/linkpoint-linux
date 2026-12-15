/*
 * Linkpoint Viewer for Linux — session controller implementation.
 *
 * SPDX-License-Identifier: MIT
 */
#include "linkpoint_linux/SessionController.h"

#include <QtConcurrent/QtConcurrent>
#include <QFile>
#include <QSettings>
#include <QUuid>
#include <cstring>

#include "linkpoint_base.h"
#include "linkpoint_linux/TeleportFailurePolicy.h"
#include "linkpoint_linux/SocialProfileContacts.h"
#include "linkpoint_linux/Version.h"

namespace linkpoint {

namespace {
// Distro string for LoginRequest.platformVersion, read from
// /etc/os-release (PRETTY_NAME). Falls back to "Linux".
QString readPlatformVersion() {
    QFile f("/etc/os-release");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString text = QString::fromUtf8(f.readAll());
        for (const QString& line : text.split('\n')) {
            if (line.startsWith("PRETTY_NAME=")) {
                QString v = line.mid(QString("PRETTY_NAME=").size()).trimmed();
                return v.remove('"');
            }
        }
    }
    return "Linux";
}

// Per-install device id. A random id kept on this install; the base
// hashes it into the id0/mac login fields and never sends it raw
// (LoginRequest.deviceId). Persisted under XDG config, not in the repo.
QString loadOrCreateDeviceId() {
    QSettings settings("Linkpoint", "Linkpoint Viewer");
    QString id = settings.value("device/id").toString();
    if (id.isEmpty()) {
        id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        settings.setValue("device/id", id);
    }
    return id;
}
} // namespace

SessionController::SessionController(QObject* parent)
    : QObject(parent)
    , m_platformVersion(readPlatformVersion())
    , m_deviceId(loadOrCreateDeviceId()) {}

void SessionController::login(const LoginForm& form) {
    // lp_login blocks on the grid: run it off the UI thread. The
    // password is copied into the request here and the form's copy is
    // the caller's to clear; nothing is retained after the attempt.
    const QByteArray gridKey = form.gridKey.toUtf8();
    const QByteArray gridUrl = form.gridLoginUrl.toUtf8();
    const QByteArray username = form.username.toUtf8();
    const QByteArray password = form.password.toUtf8();
    const QByteArray start = form.start.toUtf8();
    const QByteArray deviceId = m_deviceId.toUtf8();
    const QByteArray platformVersion = m_platformVersion.toUtf8();

    QFuture<LpLoginResult> future = QtConcurrent::run([=] {
        LpLoginRequest req{};
        req.grid_key = gridKey.constData();
        req.grid_login_url = gridUrl.isEmpty() ? nullptr : gridUrl.constData();
        req.username = username.constData();
        req.password = password.constData();
        req.start = start.constData();
        req.mfa_token = "";
        req.mfa_hash = "";
        req.device_id = deviceId.constData();
        req.platform = "Linux";
        req.platform_version = platformVersion.constData();
        // The shell's real stamped build version (CMake project
        // VERSION via LINKPOINT_VERSION, cycle 452): login sends
        // it as `version` and folds it into viewer_digest. Until
        // this was set the field was NULL and every Linux login
        // silently used the base's 2.0.0 fallback, which the
        // LpLoginRequest contract says a shell must not ship.
        // tos_accepted / critical_read stay 0 (value-initialised):
        // no ToS/critical UI is wired in this shell yet, and the
        // contract forbids hardcoding either assertion.
        req.viewer_version = LINKPOINT_VERSION;

        LpLoginResult out{};
        char errorBuf[512] = {};
        char errorCode[64] = {};
        const int rc = lp_login(&req, &out, errorBuf, sizeof(errorBuf),
                                errorCode, sizeof(errorCode));
        if (rc != 0) {
            // Signal failure through the result's message slot is not
            // possible (out is untouched on failure), so stash the
            // error in the message field of a sentinel result: the
            // watcher below reads it back out. circuit_code == -1
            // marks the sentinel; a real login never has -1.
            LpLoginResult failed{};
            failed.circuit_code = -1;
            QByteArray msg = QByteArray(errorBuf);
            QByteArray code = QByteArray(errorCode);
            // Pack "code|message" — unpacked in the continuation.
            const QByteArray packed = code + "|" + msg;
            const int n = qMin<int>(packed.size(), 511);
            memcpy(failed.message, packed.constData(), n);
            failed.message[n] = '\0';
            return failed;
        }
        return out;
    });

    QFutureWatcher<LpLoginResult>* watcher = new QFutureWatcher<LpLoginResult>(this);
    connect(watcher, &QFutureWatcher<LpLoginResult>::finished, this, [=] {
        const LpLoginResult r = watcher->result();
        watcher->deleteLater();
        if (r.circuit_code == -1) {
            const QString packed = QString::fromUtf8(r.message);
            const int sep = packed.indexOf('|');
            emit loginFailed(sep >= 0 ? packed.mid(sep + 1) : packed,
                             sep >= 0 ? packed.left(sep) : QString("login_failed"));
            return;
        }
        SessionInfo s;
        s.agentId = QString::fromUtf8(r.agent_id);
        s.sessionId = QString::fromUtf8(r.session_id);
        s.secureSessionId = QString::fromUtf8(r.secure_session_id);
        s.circuitCode = r.circuit_code;
        s.simIp = QString::fromUtf8(r.sim_ip);
        s.simPort = r.sim_port;
        s.seedCapability = QString::fromUtf8(r.seed_capability);
        s.firstName = QString::fromUtf8(r.first_name);
        s.lastName = QString::fromUtf8(r.last_name);
        s.regionX = r.region_x;
        s.regionY = r.region_y;
        s.message = QString::fromUtf8(r.message);
        s.mfaHash = QString::fromUtf8(r.mfa_hash);
        s.firstLoginKnown = (r.first_login != -1);
        s.firstLogin = (r.first_login == 1);
        s.inventoryRootId = QString::fromUtf8(r.inventory_root_id);
        setSession(s);
        emit loginSucceeded(s);
    });
    watcher->setFuture(future);
}

void SessionController::logout() {
    if (!m_loggedIn) return;
    lp_logout();
    const QString wasDisplayName = displayName();
    m_loggedIn = false;
    m_session = SessionInfo{};
    emit loggedInChanged(false);
    if (!wasDisplayName.isEmpty())
        emit displayNameChanged(QString());
    emit loggedOut();
}

void SessionController::openResidentProfile(
        const QString& residentId,
        const QString& displayName) {
    namespace sp = linkpoint::socialprofile;
    const std::string id = residentId.toStdString();
    if (!sp::hasValidUuid(id)) {
        emit residentProfileNotice(
            QStringLiteral("Resident UUID is unresolved."),
            residentId,
            static_cast<int>(sp::LoadState::Unavailable));
        return;
    }
    const sp::Outcome o = sp::pendingOutcome(
        sp::Verb::FetchProfile, m_loggedIn, id);
    const sp::LoadResolution r = sp::resolveLoad(o, true);
    emit residentProfileNotice(
        displayName + QStringLiteral(": ") +
            QString::fromUtf8(o.reason),
        residentId, static_cast<int>(r.state));
}

void SessionController::reportTeleportFailure(
        const QString& rawReason, const QString& localeTag,
        bool reconnecting, bool transientRecovery) {
    namespace tf = linkpoint::teleportfailure;
    const tf::Classified c =
        tf::classifyFailure(rawReason.toStdString());
    const std::string text =
        tf::localizedMessage(c, localeTag.toStdString());
    emit teleportFailureNotice(
        QString::fromUtf8(text),
        c.reasonCode ? QString::fromUtf8(*c.reasonCode)
                     : QString(),
        c.expectedUserError,
        tf::shouldAutoReport(c, transientRecovery,
                             reconnecting));
}

void SessionController::setSession(const SessionInfo& session) {
    // GUI thread only (watcher continuation); equality-
    // guarded NOTIFY (c615): same-value re-login emits
    // nothing for unchanged properties.
    const bool wasLoggedIn = m_loggedIn;
    const QString wasDisplayName = displayName();
    m_session = session;
    m_loggedIn = true;
    if (!wasLoggedIn) emit loggedInChanged(true);
    if (displayName() != wasDisplayName)
        emit displayNameChanged(displayName());
}

} // namespace linkpoint
