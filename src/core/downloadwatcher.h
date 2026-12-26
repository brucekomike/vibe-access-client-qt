#pragma once

#include "catalog.h"

#include <QList>
#include <QString>

namespace vibe {

struct DetectedDownload {
    QString productId;
    QString productName;
    QString version;
    QString channel;
    QString platform;
    ArtifactInfo artifact;
    QString sourcePath;
    QString storedPath;
};

struct WatchScanResult {
    QList<DetectedDownload> detected;
    int skippedPartial = 0;
    int skippedHashMismatch = 0;
    int skippedAlreadyStored = 0;
};

// Returns true for common in-progress browser/downloader temporary filenames.
bool isPartialDownloadFile(const QString &fileName);

// Extracts the expected local filename from an artifact's downloadUrl or storage key.
QString expectedArtifactFileName(const ArtifactInfo &artifact);

// Scans watchDir for completed catalog artifacts, verifies size & SHA-256, and moves
// matches into storageDir (using rename, with copy + verify + remove fallback).
// Never overwrites an already-verified file in storageDir.
WatchScanResult scanAndMoveDownloads(const CatalogDoc &catalog, const QString &channel,
                                     const QString &hostPlatform, const QString &watchDir,
                                     const QString &storageDir);

}  // namespace vibe
