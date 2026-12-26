#pragma once

#include "http.h"
#include "receipts.h"

#include <QObject>
#include <QString>
#include <QStringList>

namespace vibe {

struct InstallPlan {
    QString productId;
    QString version;
    QString channel;
    QString platform;
    QString kind;
    QString installType;
    QString installName;
    QString productCode;
    QStringList installArgs;
    QString sha256;
    qint64 size = 0;
};

QString currentPlatformKey();
QStringList candidatePlatformKeys(const QString &platform);

// Returns an empty string when size and SHA-256 match, otherwise a user-safe error.
QString verifyArtifactFile(const QString &path, qint64 expectedSize, const QString &expectedSha256);

// Downloads artifacts to a staging directory, verifies them, runs the platform installer, and writes a receipt.
class Installer : public QObject {
    Q_OBJECT

public:
    Installer(HttpTransport *transport, const QString &stagingDirectory, const ReceiptStore &receipts,
              QObject *parent = nullptr);

    bool isBusy() const { return m_busy; }
    QString stagingDirectory() const { return m_stagingDirectory; }
    void setStagingDirectory(const QString &directory) { m_stagingDirectory = directory; }
    bool autoInstall() const { return m_autoInstall; }
    void setAutoInstall(bool enabled) { m_autoInstall = enabled; }
    QString lastSavedPath() const { return m_lastSavedPath; }
    // request must already be signed by the caller (e.g. OSS V1).
    void install(const InstallPlan &plan, const HttpRequest &request);
    // Verifies and installs an already-downloaded local file without deleting it afterward.
    void installLocalFile(const InstallPlan &plan, const QString &localPath);

signals:
    void progress(const QString &productId, qint64 received, qint64 total);
    void finished(const QString &productId, bool ok, const QString &error);

private:
    void handleDownloaded(const InstallPlan &plan, const QString &path, const HttpResponse &response);

    HttpTransport *m_transport;
    QString m_stagingDirectory;
    ReceiptStore m_receipts;
    bool m_busy = false;
    bool m_autoInstall = true;
    QString m_lastSavedPath;
};

}  // namespace vibe
