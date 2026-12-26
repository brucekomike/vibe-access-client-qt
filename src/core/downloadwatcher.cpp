#include "downloadwatcher.h"

#include "installer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QUrl>

namespace vibe {

namespace {

bool verifyFileMatch(const QString &path, const ArtifactInfo &artifact)
{
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile() || info.size() <= 0) {
        return false;
    }
    if (artifact.size > 0 && !artifact.sha256.isEmpty()) {
        return verifyArtifactFile(path, artifact.size, artifact.sha256).isEmpty();
    }
    if (artifact.size > 0 && info.size() != artifact.size) {
        return false;
    }
    return true;
}

bool moveVerifiedFile(const QString &sourcePath, const QString &targetPath, const ArtifactInfo &artifact)
{
    if (QFile::rename(sourcePath, targetPath)) {
        return true;
    }
    // Cross-volume fallback: copy to temp file, verify, atomically rename, then remove source.
    const QString tempTarget = targetPath + QStringLiteral(".part");
    QFile::remove(tempTarget);
    if (!QFile::copy(sourcePath, tempTarget)) {
        QFile::remove(tempTarget);
        return false;
    }
    if (!verifyFileMatch(tempTarget, artifact)) {
        QFile::remove(tempTarget);
        return false;
    }
    if (QFile::exists(targetPath)) {
        QFile::remove(tempTarget);
        return false;
    }
    if (!QFile::rename(tempTarget, targetPath)) {
        QFile::remove(tempTarget);
        return false;
    }
    QFile::remove(sourcePath);
    return true;
}

QString normalizedDirPath(const QString &path)
{
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }
    const QFileInfo info(trimmed);
    const QString canonical = info.canonicalFilePath();
    return QDir::cleanPath(canonical.isEmpty() ? info.absoluteFilePath() : canonical);
}

}  // namespace

bool isPartialDownloadFile(const QString &fileName)
{
    const QString lower = fileName.trimmed().toLower();
    return lower.endsWith(QLatin1StringView(".part"))
        || lower.endsWith(QLatin1StringView(".crdownload"))
        || lower.endsWith(QLatin1StringView(".tmp"))
        || lower.endsWith(QLatin1StringView(".download"))
        || lower.endsWith(QLatin1StringView(".partial"));
}

QString expectedArtifactFileName(const ArtifactInfo &artifact)
{
    if (!artifact.downloadUrl.isEmpty()) {
        const QString name = QFileInfo(QUrl(artifact.downloadUrl).path()).fileName();
        if (!name.isEmpty()) {
            return name;
        }
    }
    if (!artifact.key.isEmpty()) {
        const QString name = QFileInfo(artifact.key).fileName();
        if (!name.isEmpty()) {
            return name;
        }
    }
    return QString();
}

WatchScanResult scanAndMoveDownloads(const CatalogDoc &catalog, const QString &channel,
                                     const QString &hostPlatform, const QString &watchDir,
                                     const QString &storageDir)
{
    WatchScanResult result;
    const QString normWatch = normalizedDirPath(watchDir);
    const QString normStorage = normalizedDirPath(storageDir);
    if (normWatch.isEmpty() || normStorage.isEmpty()) {
        return result;
    }
    const QDir wDir(normWatch);
    if (!wDir.exists()) {
        return result;
    }
    // Avoid moving files onto themselves if watch and storage directories match.
    if (normWatch.compare(normStorage, Qt::CaseInsensitive) == 0) {
        return result;
    }

    const QStringList candidates = candidatePlatformKeys(hostPlatform);
    for (const ProductInfo &product : catalog.products) {
        const auto chIt = product.channels.constFind(channel);
        if (chIt == product.channels.constEnd()) {
            continue;
        }
        QString matchedPlatform;
        for (const QString &candidate : candidates) {
            if (chIt->artifacts.contains(candidate)) {
                matchedPlatform = candidate;
                break;
            }
        }
        if (matchedPlatform.isEmpty()) {
            continue;
        }

        const ArtifactInfo artifact = chIt->artifacts.value(matchedPlatform);
        const QString fileName = expectedArtifactFileName(artifact);
        if (fileName.isEmpty() || isPartialDownloadFile(fileName)) {
            continue;
        }

        const QString sourcePath = wDir.filePath(fileName);
        const QFileInfo sourceInfo(sourcePath);
        if (!sourceInfo.exists() || !sourceInfo.isFile()) {
            continue;
        }
        if (sourceInfo.size() <= 0) {
            ++result.skippedPartial;
            continue;
        }
        if (!verifyFileMatch(sourcePath, artifact)) {
            ++result.skippedHashMismatch;
            continue;
        }

        const QString targetPath = QDir(normStorage).filePath(fileName);
        if (QFileInfo::exists(targetPath) && verifyFileMatch(targetPath, artifact)) {
            ++result.skippedAlreadyStored;
            continue;
        }

        if (!QDir().mkpath(normStorage)) {
            continue;
        }
        if (!moveVerifiedFile(sourcePath, targetPath, artifact)) {
            continue;
        }

        DetectedDownload detected;
        detected.productId = product.id;
        detected.productName = product.name;
        detected.version = chIt->version;
        detected.channel = channel;
        detected.platform = matchedPlatform;
        detected.artifact = artifact;
        detected.sourcePath = sourcePath;
        detected.storedPath = targetPath;
        result.detected.append(detected);
    }

    return result;
}

}  // namespace vibe
