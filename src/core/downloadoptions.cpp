#include "downloadoptions.h"

#include "brand.h"

#include <QDir>
#include <QStandardPaths>
#include <QUrl>

namespace vibe {

namespace {

const QString kDownloadDirKey = QStringLiteral("download/dir");
const QString kWatchDirKey = QStringLiteral("download/watchDir");
const QString kMirrorModeKey = QStringLiteral("download/mirrorMode");
const QString kCustomMirrorKey = QStringLiteral("download/customMirrorPrefix");
const QString kAutoInstallKey = QStringLiteral("download/autoInstall");
const QString kFallbackBrowserKey = QStringLiteral("download/fallbackToBrowser");

const QString kGhProxyNet = QStringLiteral("https://ghproxy.net/");
const QString kGhProxyCom = QStringLiteral("https://gh-proxy.com/");

bool isGitHubHost(const QString &host)
{
    const QString lower = host.toLower();
    return lower == QLatin1StringView("github.com")
        || lower == QLatin1StringView("raw.githubusercontent.com")
        || lower == QLatin1StringView("objects.githubusercontent.com");
}

QString normalizeMirrorPrefix(const QString &prefix)
{
    QString trimmed = prefix.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }
    if (!trimmed.endsWith(QLatin1Char('/'))) {
        trimmed.append(QLatin1Char('/'));
    }
    return trimmed;
}

}  // namespace

QVariantMap DownloadOptions::toVariantMap() const
{
    QVariantMap map;
    const QString effectiveDir = downloadDir.trimmed().isEmpty() ? defaultDownloadDirectory() : downloadDir.trimmed();
    const QString effectiveWatchDir = watchDir.trimmed().isEmpty() ? defaultWatchDirectory() : watchDir.trimmed();
    const QString prefix = mirrorPrefixForMode(mirrorMode, customMirrorPrefix);
    map.insert(QStringLiteral("downloadDir"), effectiveDir);
    map.insert(QStringLiteral("watchDir"), effectiveWatchDir);
    map.insert(QStringLiteral("mirrorMode"), mirrorMode);
    map.insert(QStringLiteral("customMirrorPrefix"), customMirrorPrefix);
    map.insert(QStringLiteral("mirrorPrefix"), prefix);
    map.insert(QStringLiteral("autoInstall"), autoInstall);
    map.insert(QStringLiteral("fallbackToBrowser"), fallbackToBrowser);
    return map;
}

QString defaultDownloadDirectory()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (!base.isEmpty()) {
        return QDir(base).filePath(QStringLiteral("VibeAccess"));
    }
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(appData).filePath(QStringLiteral("downloads"));
}

QString defaultWatchDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
}

QStringList supportedMirrorModes()
{
    return {
        QStringLiteral("direct"),
        QStringLiteral("ghproxy.net"),
        QStringLiteral("gh-proxy.com"),
        QStringLiteral("custom"),
    };
}

bool isValidMirrorPrefix(const QString &prefix)
{
    const QString normalized = normalizeMirrorPrefix(prefix);
    if (normalized.isEmpty()) {
        return false;
    }
    return isWebUrl(normalized);
}

QString mirrorPrefixForMode(const QString &mode, const QString &customPrefix)
{
    const QString m = mode.trimmed().toLower();
    if (m == QLatin1StringView("ghproxy.net")) {
        return kGhProxyNet;
    }
    if (m == QLatin1StringView("gh-proxy.com")) {
        return kGhProxyCom;
    }
    if (m == QLatin1StringView("custom")) {
        const QString normalized = normalizeMirrorPrefix(customPrefix);
        return isValidMirrorPrefix(normalized) ? normalized : QString();
    }
    return QString();
}

QString resolveDownloadUrl(const QString &rawUrl, const QString &mirrorPrefix)
{
    const QString trimmedUrl = rawUrl.trimmed();
    if (trimmedUrl.isEmpty()) {
        return QString();
    }
    const QString prefix = normalizeMirrorPrefix(mirrorPrefix);
    if (!isValidMirrorPrefix(prefix)) {
        return trimmedUrl;
    }
    // Idempotent: do not double-prefix if the URL already starts with this mirror prefix.
    if (trimmedUrl.startsWith(prefix, Qt::CaseInsensitive)) {
        return trimmedUrl;
    }
    const QUrl parsed(trimmedUrl);
    if (!parsed.isValid() || !isGitHubHost(parsed.host())) {
        return trimmedUrl;
    }
    return prefix + trimmedUrl;
}

DownloadOptions loadDownloadOptions(const QSettings &settings)
{
    DownloadOptions opts;
    opts.downloadDir = settings.value(kDownloadDirKey, defaultDownloadDirectory()).toString().trimmed();
    if (opts.downloadDir.isEmpty()) {
        opts.downloadDir = defaultDownloadDirectory();
    }
    opts.watchDir = settings.value(kWatchDirKey, defaultWatchDirectory()).toString().trimmed();
    if (opts.watchDir.isEmpty()) {
        opts.watchDir = defaultWatchDirectory();
    }
    const QString mode = settings.value(kMirrorModeKey, QStringLiteral("direct")).toString().trimmed().toLower();
    opts.mirrorMode = supportedMirrorModes().contains(mode) ? mode : QStringLiteral("direct");
    opts.customMirrorPrefix = settings.value(kCustomMirrorKey).toString().trimmed();
    opts.autoInstall = settings.value(kAutoInstallKey, true).toBool();
    opts.fallbackToBrowser = settings.value(kFallbackBrowserKey, true).toBool();
    return opts;
}

void saveDownloadOptions(QSettings &settings, const DownloadOptions &options)
{
    const QString dir = options.downloadDir.trimmed().isEmpty()
        ? defaultDownloadDirectory()
        : options.downloadDir.trimmed();
    const QString mode = supportedMirrorModes().contains(options.mirrorMode.trimmed().toLower())
        ? options.mirrorMode.trimmed().toLower()
        : QStringLiteral("direct");
    const QString watch = options.watchDir.trimmed().isEmpty()
        ? defaultWatchDirectory()
        : options.watchDir.trimmed();
    settings.setValue(kDownloadDirKey, dir);
    settings.setValue(kWatchDirKey, watch);
    settings.setValue(kMirrorModeKey, mode);
    settings.setValue(kCustomMirrorKey, options.customMirrorPrefix.trimmed());
    settings.setValue(kAutoInstallKey, options.autoInstall);
    settings.setValue(kFallbackBrowserKey, options.fallbackToBrowser);
}

void resetDownloadOptions(QSettings &settings)
{
    settings.remove(kDownloadDirKey);
    settings.remove(kWatchDirKey);
    settings.remove(kMirrorModeKey);
    settings.remove(kCustomMirrorKey);
    settings.remove(kAutoInstallKey);
    settings.remove(kFallbackBrowserKey);
}

}  // namespace vibe
