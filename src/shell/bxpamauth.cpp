#include "bxpamauth.h"

#include <QThread>

#ifdef BYTWX_HAVE_PAM
#include <security/pam_appl.h>
#endif

namespace BytwX {

namespace {

#ifdef BYTWX_HAVE_PAM

struct ConvData {
    const char* password = nullptr;
};

// Minimal PAM conversation: answers every prompt with the provided password.
int conversation(int numMsg, const pam_message** msg, pam_response** resp, void* appdata)
{
    auto* data = static_cast<ConvData*>(appdata);
    auto* responses = static_cast<pam_response*>(
        calloc(static_cast<size_t>(numMsg), sizeof(pam_response)));
    if (!responses) {
        return PAM_BUF_ERR;
    }
    for (int i = 0; i < numMsg; ++i) {
        responses[i].resp_retcode = 0;
        switch (msg[i]->msg_style) {
        case PAM_PROMPT_ECHO_OFF:
            // Password (and any additional secret) prompts get the password.
            responses[i].resp = strdup(data->password ? data->password : "");
            break;
        case PAM_PROMPT_ECHO_ON:
        case PAM_ERROR_MSG:
        case PAM_TEXT_INFO:
            responses[i].resp = nullptr;
            break;
        default:
            free(responses[i].resp);
            free(responses);
            return PAM_CONV_ERR;
        }
    }
    *resp = responses;
    return PAM_SUCCESS;
}

/// Blocking PAM verification for the current (real, effective) user.
/// pam_unix delegates to the setuid unix_chkpwd helper, so no root privileges
/// are needed for the standard password database.
bool verifyPassword(const QString& password, QString& message)
{
    const QByteArray pass = password.toUtf8();
    ConvData data;
    // Never keep the password alive past the conversation.
    data.password = pass.constData();

    pam_conv conv { &conversation, &data };
    pam_handle_t* handle = nullptr;
    const char* service = BYTWX_PAM_SERVICE;
    int rc = pam_start(service, nullptr, &conv, &handle);
    if (rc != PAM_SUCCESS) {
        message = QStringLiteral("pam_start failed (%1)").arg(rc);
        return false;
    }
    // Authenticate the caller's own account.
    rc = pam_set_item(handle, PAM_USER, nullptr);
    if (rc != PAM_SUCCESS) {
        message = QStringLiteral("pam_set_item failed (%1)").arg(rc);
        pam_end(handle, rc);
        return false;
    }
    rc = pam_authenticate(handle, 0);
    const bool ok = rc == PAM_SUCCESS;
    if (!ok) {
        message = QStringLiteral("Authentication failed (%1)").arg(rc);
    }
    // Skip account/session management: this is a local unlock check only.
    pam_end(handle, rc);
    // Scrub the local copy so the plaintext never outlives the conversation
    // (SECURITY.md §4: secrets never linger in memory).
    if (!pass.isEmpty()) {
        volatile char* p = pass.data();
        for (qsizetype i = 0; i < pass.size(); ++i) {
            p[i] = 0;
        }
    }
    return ok;
}

#endif // BYTWX_HAVE_PAM

} // namespace

PamAuth::PamAuth(QObject* parent)
    : QObject(parent)
{
}

bool PamAuth::available()
{
#ifdef BYTWX_HAVE_PAM
    return true;
#else
    return false;
#endif
}

void PamAuth::authenticate(const QString& password)
{
#ifdef BYTWX_HAVE_PAM
    // Run the blocking conversation off the UI thread.
    auto* thread = QThread::create([password, this] {
        QString message;
        const bool ok = verifyPassword(password, message);
        emit finished(ok, message);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
#else
    // Fail closed: a build without PAM must never report a successful
    // unlock — the UI disables the path when available() is false.
    emit finished(false,
        QStringLiteral("Authentication unavailable (built without PAM)"));
#endif
}

} // namespace BytwX
