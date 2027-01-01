#pragma once

// BytwX::PamAuth — real session-lock authentication via PAM (L7 security).
//
// The lock screen must never unlock without verifying credentials (P0
// review): the unlock flow calls authenticate() which runs a PAM
// conversation in a worker thread. Builds without PAM support expose
// available() == false and the UI must fail closed — no unlock path.
//
// The PAM service defaults to "common-auth" (Ubuntu/Debian stack target:
// L2 = Ubuntu 26.04); override with BYTWX_PAM_SERVICE at configure time.

#include <QObject>
#include <QString>

namespace BytwX {

class PamAuth : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit PamAuth(QObject* parent = nullptr);

    /// True when the build linked PAM and authentication can run.
    static bool available();

    /// Run the PAM conversation for the current user (blocking — call from
    /// the QML side expects the result via the finished signal; the actual
    /// conversation runs on a worker thread).
    Q_INVOKABLE void authenticate(const QString& password);

signals:
    /// Emitted once per authenticate() call.
    void finished(bool success, const QString& message);
};

} // namespace BytwX
