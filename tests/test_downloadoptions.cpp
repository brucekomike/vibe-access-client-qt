#include "downloadoptions.h"
#include "installer.h"

#include <QCryptographicHash>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace vibe;

namespace {

class MemoryDownloadTransport final : public HttpTransport {
public:
    QByteArray body;

    void send(const HttpRequest &, ResponseHandler done) override
    {
        HttpResponse response;
        response.status = 200;
        response.body = body;
        done(response);
    }

    void download(const HttpRequest &, const QString &filePath, ProgressHandler, ResponseHandler done) override
    {
        QFile file(filePath);
        file.open(QIODevice::WriteOnly | QIODevice::Truncate);
        file.write(body);
        file.close();
        HttpResponse response;
        response.status = 200;
        done(response);
    }
};

}  // namespace

class DownloadOptionsTest : public QObject {
    Q_OBJECT

private slots:
    void defaultsAndPersistenceRoundTrip()
    {
        QTemporaryDir dir;
        QSettings settings(dir.filePath(QStringLiteral("test.ini")), QSettings::IniFormat);

        const DownloadOptions initial = loadDownloadOptions(settings);
        QVERIFY(!initial.downloadDir.isEmpty());
        QCOMPARE(initial.mirrorMode, QStringLiteral("direct"));
        QCOMPARE(initial.autoInstall, true);
        QCOMPARE(initial.fallbackToBrowser, true);

        DownloadOptions custom;
        custom.downloadDir = dir.filePath(QStringLiteral("custom-dl"));
        custom.mirrorMode = QStringLiteral("custom");
        custom.customMirrorPrefix = QStringLiteral("https://mirror.example.cn/gh/");
        custom.autoInstall = false;
        custom.fallbackToBrowser = false;
        saveDownloadOptions(settings, custom);
        settings.sync();

        QSettings reloaded(dir.filePath(QStringLiteral("test.ini")), QSettings::IniFormat);
        const DownloadOptions loaded = loadDownloadOptions(reloaded);
        QCOMPARE(loaded.downloadDir, custom.downloadDir);
        QCOMPARE(loaded.mirrorMode, QStringLiteral("custom"));
        QCOMPARE(loaded.customMirrorPrefix, custom.customMirrorPrefix);
        QCOMPARE(loaded.autoInstall, false);
        QCOMPARE(loaded.fallbackToBrowser, false);

        resetDownloadOptions(reloaded);
        reloaded.sync();
        const DownloadOptions afterReset = loadDownloadOptions(reloaded);
        QCOMPARE(afterReset.mirrorMode, QStringLiteral("direct"));
        QCOMPARE(afterReset.autoInstall, true);
        QCOMPARE(afterReset.fallbackToBrowser, true);
    }

    void resolvesGitHubUrlsWithMirrorAndIsIdempotent()
    {
        const QString ghUrl = QStringLiteral(
            "https://github.com/Qing-Audio/qing-releases/releases/download/v1.0.0/App.zip");
        const QString rawUrl = QStringLiteral(
            "https://raw.githubusercontent.com/Qing-Audio/qing-releases/main/index.json");
        const QString otherUrl = QStringLiteral("https://cdn.example.com/files/App.zip");

        QCOMPARE(resolveDownloadUrl(ghUrl, QString()), ghUrl);
        QCOMPARE(resolveDownloadUrl(ghUrl, QStringLiteral("ftp://bad.mirror/")), ghUrl);

        const QString ghProxy = mirrorPrefixForMode(QStringLiteral("ghproxy.net"));
        QCOMPARE(ghProxy, QStringLiteral("https://ghproxy.net/"));
        const QString rewritten = resolveDownloadUrl(ghUrl, ghProxy);
        QCOMPARE(rewritten, QStringLiteral("https://ghproxy.net/") + ghUrl);
        // Idempotent when already prefixed.
        QCOMPARE(resolveDownloadUrl(rewritten, ghProxy), rewritten);

        const QString rawRewritten = resolveDownloadUrl(rawUrl, mirrorPrefixForMode(QStringLiteral("gh-proxy.com")));
        QCOMPARE(rawRewritten, QStringLiteral("https://gh-proxy.com/") + rawUrl);

        // Non-GitHub URLs are left untouched.
        QCOMPARE(resolveDownloadUrl(otherUrl, ghProxy), otherUrl);
    }

    void customMirrorNormalizesTrailingSlash()
    {
        QCOMPARE(mirrorPrefixForMode(QStringLiteral("custom"), QStringLiteral("https://cn.example.com")),
                 QStringLiteral("https://cn.example.com/"));
        QVERIFY(mirrorPrefixForMode(QStringLiteral("custom"), QStringLiteral("not-a-url")).isEmpty());
    }

    void installerPreservesFileWhenAutoInstallDisabled()
    {
        QTemporaryDir dir;
        MemoryDownloadTransport transport;
        transport.body = "verified archive payload";
        const QString sha = QString::fromLatin1(
            QCryptographicHash::hash(transport.body, QCryptographicHash::Sha256).toHex());

        ReceiptStore receipts(dir.filePath(QStringLiteral("receipts")));
        const QString dlDir = dir.filePath(QStringLiteral("downloads"));
        Installer installer(&transport, dlDir, receipts);
        installer.setAutoInstall(false);

        InstallPlan plan;
        plan.productId = QStringLiteral("com.qingaudio.test");
        plan.version = QStringLiteral("1.0.0");
        plan.channel = QStringLiteral("stable");
        plan.platform = currentPlatformKey();
        plan.kind = QStringLiteral("zip");
        plan.installType = QStringLiteral("app-bundle");
        plan.installName = QStringLiteral("Test.app");
        plan.size = transport.body.size();
        plan.sha256 = sha;

        QSignalSpy finished(&installer, &Installer::finished);
        HttpRequest request;
        request.url = QUrl(QStringLiteral("https://github.com/Qing-Audio/test/releases/download/v1.0.0/TestApp.zip"));
        installer.install(plan, request);

        QCOMPARE(finished.count(), 1);
        QCOMPARE(finished.first().at(1).toBool(), true);
        QVERIFY(installer.lastSavedPath().endsWith(QStringLiteral("TestApp.zip")));
        QVERIFY(QFile::exists(installer.lastSavedPath()));
    }
};

QTEST_APPLESS_MAIN(DownloadOptionsTest)
#include "test_downloadoptions.moc"
