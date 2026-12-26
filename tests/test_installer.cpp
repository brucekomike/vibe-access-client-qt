#include "installer.h"

#include <QCryptographicHash>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace vibe;

namespace {

// Writes the body to the requested path and answers 200 synchronously.
class FakeTransport final : public HttpTransport {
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

class InstallerTest : public QObject {
    Q_OBJECT

private slots:
    void verifyAcceptsMatchingArtifact()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath(QStringLiteral("a.bin")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("hello");
        file.close();
        const QString sha = QString::fromLatin1(QCryptographicHash::hash("hello", QCryptographicHash::Sha256).toHex());
        QVERIFY(verifyArtifactFile(file.fileName(), 5, sha).isEmpty());
    }

    void verifyRejectsShaMismatch()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath(QStringLiteral("a.bin")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("hello");
        file.close();
        const QString wrong = QString(64, QLatin1Char('0'));
        QVERIFY(!verifyArtifactFile(file.fileName(), 5, wrong).isEmpty());
    }

    void verifyRejectsSizeMismatch()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath(QStringLiteral("a.bin")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("hello");
        file.close();
        QVERIFY(!verifyArtifactFile(file.fileName(), 6, QString(64, QLatin1Char('0'))).isEmpty());
    }

    void installerFailsOnShaMismatchAndWritesNoReceipt()
    {
        QTemporaryDir dir;
        FakeTransport transport;
        transport.body = "tampered payload";
        ReceiptStore receipts(dir.filePath(QStringLiteral("receipts")));
        Installer installer(&transport, dir.filePath(QStringLiteral("staging")), receipts);

        InstallPlan plan;
        plan.productId = QStringLiteral("com.example.editor");
        plan.version = QStringLiteral("1.2.0");
        plan.channel = QStringLiteral("stable");
        plan.platform = currentPlatformKey();
        plan.kind = QStringLiteral("zip");
        plan.installType = QStringLiteral("app-bundle");
        plan.installName = QStringLiteral("Editor.app");
        plan.size = transport.body.size();
        plan.sha256 = QString(64, QLatin1Char('a'));

        QSignalSpy finished(&installer, &Installer::finished);
        HttpRequest request;
        request.url = QUrl(QStringLiteral("https://example.com/artifact"));
        installer.install(plan, request);

        QCOMPARE(finished.count(), 1);
        const QList<QVariant> args = finished.takeFirst();
        QCOMPARE(args.at(1).toBool(), false);
        QVERIFY(!receipts.load(plan.productId).has_value());
        QVERIFY(!installer.isBusy());
    }

#if defined(Q_OS_WIN)
    void windowsExeSilentPlanPassesSupportCheck()
    {
        QTemporaryDir dir;
        FakeTransport transport;
        transport.body = "fake installer bytes";
        ReceiptStore receipts(dir.filePath(QStringLiteral("receipts")));
        Installer installer(&transport, dir.filePath(QStringLiteral("staging")), receipts);

        InstallPlan plan;
        plan.productId = QStringLiteral("com.qingaudio.qqmanager");
        plan.version = QStringLiteral("1.0.36");
        plan.channel = QStringLiteral("stable");
        plan.platform = currentPlatformKey();
        plan.kind = QStringLiteral("exe");
        plan.installType = QStringLiteral("exe-silent");
        plan.size = transport.body.size();
        plan.sha256 = QString(64, QLatin1Char('0'));

        QSignalSpy finished(&installer, &Installer::finished);
        HttpRequest request;
        request.url = QUrl(QStringLiteral("https://example.com/setup.exe"));
        installer.install(plan, request);

        QCOMPARE(finished.count(), 1);
        const QList<QVariant> args = finished.takeFirst();
        QCOMPARE(args.at(1).toBool(), false);
        QCOMPARE(args.at(2).toString(), QStringLiteral("download SHA-256 does not match the index"));
        QVERIFY(!receipts.load(plan.productId).has_value());
        QVERIFY(!installer.isBusy());
    }
#endif

    void receiptsRoundTrip()
    {
        QTemporaryDir dir;
        ReceiptStore store(dir.path());
        Receipt receipt;
        receipt.productId = QStringLiteral("com.example.editor");
        receipt.version = QStringLiteral("1.2.0");
        receipt.channel = QStringLiteral("stable");
        receipt.platform = QStringLiteral("darwin-arm64");
        receipt.sha256 = QString(64, QLatin1Char('b'));
        receipt.installedAt = QDateTime::currentDateTimeUtc();
        QVERIFY(store.save(receipt));

        const auto loaded = store.load(receipt.productId);
        QVERIFY(loaded.has_value());
        QCOMPARE(loaded->version, receipt.version);
        QCOMPARE(loaded->sha256, receipt.sha256);
        QVERIFY(!store.load(QStringLiteral("../escape")).has_value());
    }

    void candidatePlatformKeysFallback()
    {
        QCOMPARE(candidatePlatformKeys(QStringLiteral("darwin-arm64")),
                 (QStringList{QStringLiteral("darwin-arm64"), QStringLiteral("darwin-universal")}));
        QCOMPARE(candidatePlatformKeys(QStringLiteral("darwin-x64")),
                 (QStringList{QStringLiteral("darwin-x64"), QStringLiteral("darwin-x86_64"),
                              QStringLiteral("darwin-x86"), QStringLiteral("darwin-universal")}));
        QCOMPARE(candidatePlatformKeys(QStringLiteral("linux-x64")),
                 (QStringList{QStringLiteral("linux-x64")}));
    }
};

QTEST_APPLESS_MAIN(InstallerTest)
#include "test_installer.moc"
