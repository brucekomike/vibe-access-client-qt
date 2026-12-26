#include "installer.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSysInfo>

namespace vibe {

namespace {

QString platformArch()
{
    return QSysInfo::currentCpuArchitecture() == QLatin1StringView("arm64")
        || QSysInfo::currentCpuArchitecture() == QLatin1StringView("aarch64")
        ? QStringLiteral("arm64")
        : QStringLiteral("x64");
}

QString osPrefix()
{
#if defined(Q_OS_MACOS)
    return QStringLiteral("darwin");
#elif defined(Q_OS_WIN)
    return QStringLiteral("windows");
#else
    return QStringLiteral("linux");
#endif
}

bool isSupportedPlan(const InstallPlan &plan)
{
#if defined(Q_OS_MACOS)
    return plan.kind == QLatin1StringView("zip") && plan.installType == QLatin1StringView("app-bundle")
        && plan.installName.endsWith(QLatin1StringView(".app"));
#elif defined(Q_OS_WIN)
    return (plan.kind == QLatin1StringView("msi") && plan.installType == QLatin1StringView("msi"))
        || (plan.kind == QLatin1StringView("exe") && plan.installType == QLatin1StringView("exe-silent"))
        || (plan.kind == QLatin1StringView("zip") && plan.installType == QLatin1StringView("archive"));
#else
    return plan.kind == QLatin1StringView("tar.gz") && plan.installType == QLatin1StringView("archive");
#endif
}

// Runs a helper process without a shell. Only fixed binaries and file paths from the verified artifact are used.
QString runProcess(const QString &program, const QStringList &args, const QList<int> &okExitCodes)
{
    QProcess process;
    process.start(program, args);
    if (!process.waitForStarted()) {
        return QStringLiteral("cannot start installer");
    }
    process.waitForFinished(-1);
    if (process.exitStatus() != QProcess::NormalExit || !okExitCodes.contains(process.exitCode())) {
        return QStringLiteral("installer exited with an error");
    }
    return QString();
}

QString installPackage(const InstallPlan &plan, const QString &path)
{
    if (!isSupportedPlan(plan)) {
        return QStringLiteral("installer type is not supported on this platform");
    }

#if defined(Q_OS_MACOS)
    const QString destination = QDir::homePath() + QStringLiteral("/Applications");
    if (!QDir().mkpath(destination)) {
        return QStringLiteral("cannot create ~/Applications");
    }
    if (const QString error = runProcess(QStringLiteral("/usr/bin/unzip"),
                                         {QStringLiteral("-q"), QStringLiteral("-o"), path,
                                          QStringLiteral("-d"), destination},
                                         {0});
        !error.isEmpty()) {
        return error;
    }
    if (!QDir(destination).exists(plan.installName)) {
        return QStringLiteral("app bundle not found after extraction");
    }
    return QString();
#elif defined(Q_OS_WIN)
    if (plan.kind == QLatin1StringView("zip") && plan.installType == QLatin1StringView("archive")) {
        const QString destination = QDir::homePath() + QStringLiteral("/AppData/Local/VibeAccess/") + plan.productId;
        if (!QDir().mkpath(destination)) {
            return QStringLiteral("cannot create install directory");
        }
        return runProcess(QStringLiteral("tar.exe"),
                          {QStringLiteral("-xf"), QDir::toNativeSeparators(path),
                           QStringLiteral("-C"), QDir::toNativeSeparators(destination)},
                          {0});
    }
    if (plan.kind == QLatin1StringView("exe") && plan.installType == QLatin1StringView("exe-silent")) {
        return runProcess(QDir::toNativeSeparators(path), plan.installArgs, {0, 3010});
    }
    // Per-user install where the package supports it. 3010 means success with a pending reboot.
    return runProcess(QStringLiteral("msiexec"),
                      {QStringLiteral("/i"), QDir::toNativeSeparators(path), QStringLiteral("/qn"),
                       QStringLiteral("/norestart"), QStringLiteral("ALLUSERS="),
                       QStringLiteral("MSIINSTALLPERUSER=1")},
                      {0, 3010});
#else
    const QString destination = QDir::homePath() + QStringLiteral("/.local/share/VibeAccess/") + plan.productId;
    const QString staged = destination + QStringLiteral(".new");
    QDir(staged).removeRecursively();
    if (!QDir().mkpath(staged)) {
        return QStringLiteral("cannot create install directory");
    }
    if (const QString error = runProcess(QStringLiteral("tar"),
                                         {QStringLiteral("-xzf"), path, QStringLiteral("-C"), staged},
                                         {0});
        !error.isEmpty()) {
        QDir(staged).removeRecursively();
        return error;
    }
    QDir(destination).removeRecursively();
    if (!QDir().rename(staged, destination)) {
        return QStringLiteral("cannot replace the installed files");
    }
    return QString();
#endif
}

}  // namespace

QString currentPlatformKey()
{
    return osPrefix() + QLatin1Char('-') + platformArch();
}

QStringList candidatePlatformKeys(const QString &platform)
{
    if (platform == QLatin1StringView("darwin-arm64")) {
        return {QStringLiteral("darwin-arm64"), QStringLiteral("darwin-universal")};
    }
    if (platform == QLatin1StringView("darwin-x64")) {
        return {QStringLiteral("darwin-x64"), QStringLiteral("darwin-x86_64"),
                QStringLiteral("darwin-x86"), QStringLiteral("darwin-universal")};
    }
    return {platform};
}

QString verifyArtifactFile(const QString &path, qint64 expectedSize, const QString &expectedSha256)
{
    const QFileInfo info(path);
    if (!info.exists() || info.size() != expectedSize) {
        return QStringLiteral("download size does not match the index");
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QStringLiteral("cannot read the download");
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        return QStringLiteral("cannot hash the download");
    }
    if (QString::fromLatin1(hash.result().toHex()) != expectedSha256.toLower()) {
        return QStringLiteral("download SHA-256 does not match the index");
    }
    return QString();
}

Installer::Installer(HttpTransport *transport, const QString &stagingDirectory, const ReceiptStore &receipts,
                     QObject *parent)
    : QObject(parent)
    , m_transport(transport)
    , m_stagingDirectory(stagingDirectory)
    , m_receipts(receipts)
{
}

void Installer::install(const InstallPlan &plan, const HttpRequest &request)
{
    if (m_busy) {
        emit finished(plan.productId, false, QStringLiteral("another install is in progress"));
        return;
    }
    if (m_autoInstall && !isSupportedPlan(plan)) {
        emit finished(plan.productId, false, QStringLiteral("installer type is not supported on this platform"));
        return;
    }

    QDir().mkpath(m_stagingDirectory);
    QString fileName;
    if (!m_autoInstall) {
        const QString urlFileName = QFileInfo(request.url.path()).fileName();
        if (!urlFileName.isEmpty()) {
            fileName = urlFileName;
        } else {
            const QString ext = plan.kind.isEmpty() ? QStringLiteral("download") : plan.kind;
            fileName = plan.productId + QLatin1Char('-') + plan.version + QLatin1Char('-') + plan.platform + QLatin1Char('.') + ext;
        }
    } else {
        fileName = plan.productId + QLatin1Char('-') + plan.version + QLatin1Char('-') + plan.platform + QStringLiteral(".download");
    }
    const QString path = QDir(m_stagingDirectory).filePath(fileName);
    m_lastSavedPath.clear();

    m_busy = true;
    m_transport->download(
        request, path,
        [this, id = plan.productId](qint64 received, qint64 total) { emit progress(id, received, total); },
        [this, plan, path](const HttpResponse &response) { handleDownloaded(plan, path, response); });
}

void Installer::handleDownloaded(const InstallPlan &plan, const QString &path, const HttpResponse &response)
{
    auto fail = [this, &plan, &path](const QString &error) {
        QFile::remove(path);
        m_busy = false;
        emit finished(plan.productId, false, error);
    };

    if (!response.transportError.isEmpty() || response.status / 100 != 2) {
        fail(QStringLiteral("download failed"));
        return;
    }
    if (const QString error = verifyArtifactFile(path, plan.size, plan.sha256); !error.isEmpty()) {
        fail(error);
        return;
    }
    if (!m_autoInstall) {
        m_lastSavedPath = path;
        m_busy = false;
        emit finished(plan.productId, true, QString());
        return;
    }
    if (const QString error = installPackage(plan, path); !error.isEmpty()) {
        fail(error);
        return;
    }
    QFile::remove(path);

    Receipt receipt;
    receipt.productId = plan.productId;
    receipt.version = plan.version;
    receipt.channel = plan.channel;
    receipt.platform = plan.platform;
    receipt.sha256 = plan.sha256;
    receipt.installedAt = QDateTime::currentDateTimeUtc();
    QString receiptError;
    m_busy = false;
    if (!m_receipts.save(receipt, &receiptError)) {
        emit finished(plan.productId, false, QStringLiteral("installed, but the receipt could not be saved"));
        return;
    }
    emit finished(plan.productId, true, QString());
}

void Installer::installLocalFile(const InstallPlan &plan, const QString &localPath)
{
    if (m_busy) {
        emit finished(plan.productId, false, QStringLiteral("another install is in progress"));
        return;
    }
    if (!isSupportedPlan(plan)) {
        emit finished(plan.productId, false, QStringLiteral("installer type is not supported on this platform"));
        return;
    }

    m_busy = true;
    m_lastSavedPath = localPath;
    if (const QString error = verifyArtifactFile(localPath, plan.size, plan.sha256); !error.isEmpty()) {
        m_busy = false;
        emit finished(plan.productId, false, error);
        return;
    }
    if (const QString error = installPackage(plan, localPath); !error.isEmpty()) {
        m_busy = false;
        emit finished(plan.productId, false, error);
        return;
    }

    Receipt receipt;
    receipt.productId = plan.productId;
    receipt.version = plan.version;
    receipt.channel = plan.channel;
    receipt.platform = plan.platform;
    receipt.sha256 = plan.sha256;
    receipt.installedAt = QDateTime::currentDateTimeUtc();
    QString receiptError;
    m_busy = false;
    if (!m_receipts.save(receipt, &receiptError)) {
        emit finished(plan.productId, false, QStringLiteral("installed, but the receipt could not be saved"));
        return;
    }
    emit finished(plan.productId, true, QString());
}

}  // namespace vibe
