#include "downloadwatcher.h"
#include "installer.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace vibe;

namespace {

QByteArray sha256Hex(const QByteArray &data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}

CatalogDoc makeCatalog(const QByteArray &payload, const QString &fileName, const QString &platform)
{
    ArtifactInfo artifact;
    artifact.downloadUrl = QStringLiteral("https://example.com/releases/") + fileName;
    artifact.size = payload.size();
    artifact.sha256 = QString::fromLatin1(sha256Hex(payload));
    artifact.kind = QStringLiteral("exe");
    artifact.installType = QStringLiteral("exe-silent");

    ChannelInfo channel;
    channel.version = QStringLiteral("1.0.0");
    channel.artifacts.insert(platform, artifact);

    ProductInfo product;
    product.id = QStringLiteral("com.example.app");
    product.name = QStringLiteral("Example App");
    product.channels.insert(QStringLiteral("stable"), channel);

    CatalogDoc doc;
    doc.products.append(product);
    return doc;
}

void writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(data);
    file.close();
}

class DummyTransport final : public HttpTransport {
public:
    void send(const HttpRequest &, ResponseHandler done) override
    {
        HttpResponse resp;
        resp.status = 404;
        done(resp);
    }

    void download(const HttpRequest &, const QString &, ProgressHandler, ResponseHandler done) override
    {
        HttpResponse resp;
        resp.status = 404;
        done(resp);
    }
};

}  // namespace

class DownloadWatcherTest : public QObject {
    Q_OBJECT

private slots:
    void detectsAndMovesMatchingVerifiedFile()
    {
        QTemporaryDir watchDir;
        QTemporaryDir storageDir;
        const QByteArray payload("verified installer bytes");
        const QString fileName = QStringLiteral("ExampleApp-1.0.0-Setup.exe");
        const QString src = watchDir.filePath(fileName);
        writeFile(src, payload);

        const CatalogDoc catalog = makeCatalog(payload, fileName, currentPlatformKey());
        const WatchScanResult res = scanAndMoveDownloads(
            catalog, QStringLiteral("stable"), currentPlatformKey(), watchDir.path(), storageDir.path());

        QCOMPARE(res.detected.size(), 1);
        QCOMPARE(res.detected.first().productId, QStringLiteral("com.example.app"));
        QCOMPARE(res.skippedHashMismatch, 0);
        QVERIFY(!QFile::exists(src));
        const QString dst = storageDir.filePath(fileName);
        QVERIFY(QFile::exists(dst));
        QCOMPARE(verifyArtifactFile(dst, payload.size(), QString::fromLatin1(sha256Hex(payload))), QString());
    }

    void skipsPartialAndZeroByteFiles()
    {
        QVERIFY(isPartialDownloadFile(QStringLiteral("foo.exe.part")));
        QVERIFY(isPartialDownloadFile(QStringLiteral("foo.exe.CRDOWNLOAD")));
        QVERIFY(isPartialDownloadFile(QStringLiteral("foo.tmp")));
        QVERIFY(isPartialDownloadFile(QStringLiteral("foo.download")));
        QVERIFY(!isPartialDownloadFile(QStringLiteral("foo.exe")));

        QTemporaryDir watchDir;
        QTemporaryDir storageDir;
        const QByteArray payload("real payload");
        const QString fileName = QStringLiteral("ExampleApp.exe");
        writeFile(watchDir.filePath(fileName), QByteArray());
        writeFile(watchDir.filePath(fileName + QStringLiteral(".part")), payload);

        const CatalogDoc catalog = makeCatalog(payload, fileName, currentPlatformKey());
        const WatchScanResult res = scanAndMoveDownloads(
            catalog, QStringLiteral("stable"), currentPlatformKey(), watchDir.path(), storageDir.path());

        QVERIFY(res.detected.isEmpty());
        QCOMPARE(res.skippedPartial, 1);
        QVERIFY(!QFile::exists(storageDir.filePath(fileName)));
    }

    void skipsHashMismatchWithoutMoving()
    {
        QTemporaryDir watchDir;
        QTemporaryDir storageDir;
        const QByteArray expected("expected bytes");
        const QByteArray corrupt("corrupt! bytes");
        const QString fileName = QStringLiteral("ExampleApp.exe");
        const QString src = watchDir.filePath(fileName);
        writeFile(src, corrupt);

        const CatalogDoc catalog = makeCatalog(expected, fileName, currentPlatformKey());
        const WatchScanResult res = scanAndMoveDownloads(
            catalog, QStringLiteral("stable"), currentPlatformKey(), watchDir.path(), storageDir.path());

        QVERIFY(res.detected.isEmpty());
        QCOMPARE(res.skippedHashMismatch, 1);
        QVERIFY(QFile::exists(src));
        QVERIFY(!QFile::exists(storageDir.filePath(fileName)));
    }

    void neverOverwritesAlreadyVerifiedFile()
    {
        QTemporaryDir watchDir;
        QTemporaryDir storageDir;
        const QByteArray payload("same verified content");
        const QString fileName = QStringLiteral("ExampleApp.exe");
        const QString src = watchDir.filePath(fileName);
        const QString dst = storageDir.filePath(fileName);
        writeFile(src, payload);
        writeFile(dst, payload);

        const CatalogDoc catalog = makeCatalog(payload, fileName, currentPlatformKey());
        const WatchScanResult res = scanAndMoveDownloads(
            catalog, QStringLiteral("stable"), currentPlatformKey(), watchDir.path(), storageDir.path());

        QVERIFY(res.detected.isEmpty());
        QCOMPARE(res.skippedAlreadyStored, 1);
        QVERIFY(QFile::exists(src));
        QVERIFY(QFile::exists(dst));
    }

    void sameDirectoryIsNoOp()
    {
        QTemporaryDir dir;
        const QByteArray payload("payload bytes");
        const QString fileName = QStringLiteral("ExampleApp.exe");
        writeFile(dir.filePath(fileName), payload);

        const CatalogDoc catalog = makeCatalog(payload, fileName, currentPlatformKey());
        const WatchScanResult res = scanAndMoveDownloads(
            catalog, QStringLiteral("stable"), currentPlatformKey(), dir.path(), dir.path());

        QVERIFY(res.detected.isEmpty());
        QVERIFY(QFile::exists(dir.filePath(fileName)));
    }

    void installLocalFilePreservesFileOnHashMismatch()
    {
        QTemporaryDir dir;
        const QByteArray payload("tampered local file");
        const QString path = dir.filePath(QStringLiteral("setup.exe"));
        writeFile(path, payload);

        DummyTransport transport;
        ReceiptStore receipts(dir.filePath(QStringLiteral("receipts")));
        Installer installer(&transport, dir.path(), receipts);

        InstallPlan plan;
        plan.productId = QStringLiteral("com.example.app");
        plan.version = QStringLiteral("1.0.0");
        plan.channel = QStringLiteral("stable");
        plan.platform = currentPlatformKey();
#if defined(Q_OS_MACOS)
        plan.kind = QStringLiteral("zip");
        plan.installType = QStringLiteral("app-bundle");
        plan.installName = QStringLiteral("Example.app");
#elif defined(Q_OS_WIN)
        plan.kind = QStringLiteral("exe");
        plan.installType = QStringLiteral("exe-silent");
#else
        plan.kind = QStringLiteral("tar.gz");
        plan.installType = QStringLiteral("archive");
#endif
        plan.size = payload.size();
        plan.sha256 = QString(64, QLatin1Char('0'));

        QSignalSpy finished(&installer, &Installer::finished);
        installer.installLocalFile(plan, path);

        QCOMPARE(finished.count(), 1);
        QCOMPARE(finished.first().at(1).toBool(), false);
        QVERIFY(QFile::exists(path));
        QVERIFY(!installer.isBusy());
    }
};

QTEST_APPLESS_MAIN(DownloadWatcherTest)
#include "test_downloadwatcher.moc"
