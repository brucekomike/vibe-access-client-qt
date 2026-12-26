#pragma once

#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace vibe {

struct DownloadOptions {
    QString downloadDir;
    QString watchDir;
    QString mirrorMode = QStringLiteral("direct");  // direct | ghproxy.net | gh-proxy.com | custom
    QString customMirrorPrefix;
    bool autoInstall = true;
    bool fallbackToBrowser = true;

    QVariantMap toVariantMap() const;
};

QString defaultDownloadDirectory();
QString defaultWatchDirectory();
QStringList supportedMirrorModes();
QString mirrorPrefixForMode(const QString &mode, const QString &customPrefix = QString());
bool isValidMirrorPrefix(const QString &prefix);

// Rewrites GitHub release/raw URLs through the given mirror prefix when valid.
// Leaves non-GitHub URLs and empty/invalid prefixes unchanged.
QString resolveDownloadUrl(const QString &rawUrl, const QString &mirrorPrefix);

DownloadOptions loadDownloadOptions(const QSettings &settings);
void saveDownloadOptions(QSettings &settings, const DownloadOptions &options);
void resetDownloadOptions(QSettings &settings);

}  // namespace vibe
