#include "ossv1.h"

#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QTest>
#include <QTimeZone>

using namespace vibe;

class OssTest : public QObject {
    Q_OBJECT

private slots:
    void stringToSignMatchesOssV1Layout()
    {
        QMap<QByteArray, QByteArray> headers;
        headers.insert("x-oss-security-token", "TOKEN");
        headers.insert("x-oss-date", "x");
        headers.insert("accept", "ignored");

        const QByteArray sts = ossStringToSign("GET", "", "", "Wed, 04 Nov 2026 03:00:00 GMT", headers,
                                               "/vibe-access/products/a/b.zip");
        const QByteArray expected = "GET\n\n\nWed, 04 Nov 2026 03:00:00 GMT\n"
                                    "x-oss-date:x\nx-oss-security-token:TOKEN\n"
                                    "/vibe-access/products/a/b.zip";
        QCOMPARE(sts, expected);
    }

    void signatureIsBase64HmacSha1()
    {
        const QByteArray sts = "GET\n\n\nWed, 04 Nov 2026 03:00:00 GMT\n/bucket/key";
        const QByteArray expected = QMessageAuthenticationCode::hash(sts, "secret", QCryptographicHash::Sha1).toBase64();
        QCOMPARE(ossSignature(sts, QStringLiteral("secret")), expected);
    }

    void signRequestAddsAuthorizationAndSecurityToken()
    {
        HttpRequest request;
        request.url = QUrl(QStringLiteral("https://bucket.oss-cn-hangzhou.aliyuncs.com/products/x.zip"));
        const OssCredentials creds{QStringLiteral("LTAI-id"), QStringLiteral("secret"), QStringLiteral("STS-TOKEN")};
        const QDateTime now = QDateTime(QDate(2026, 11, 4), QTime(3, 0, 0), QTimeZone::UTC);
        signOssRequest(request, creds, QStringLiteral("bucket"), QStringLiteral("products/x.zip"), now);

        QCOMPARE(request.header("Date"), QByteArray("Wed, 04 Nov 2026 03:00:00 GMT"));
        QCOMPARE(request.header("x-oss-security-token"), QByteArray("STS-TOKEN"));
        QVERIFY(request.header("Authorization").startsWith("OSS LTAI-id:"));

        const QByteArray sts = ossStringToSign("GET", "", "", request.header("Date"), request.headers,
                                               "/bucket/products/x.zip");
        const QByteArray expected = "OSS LTAI-id:" + ossSignature(sts, QStringLiteral("secret"));
        QCOMPARE(request.header("Authorization"), expected);
    }

    void objectUrlUsesBucketHost()
    {
        const QUrl url = ossObjectUrl(QStringLiteral("https://oss-cn-hangzhou.aliyuncs.com"),
                                      QStringLiteral("vibe-access"), QStringLiteral("products/a/b.zip"));
        QCOMPARE(url.host(), QStringLiteral("vibe-access.oss-cn-hangzhou.aliyuncs.com"));
        QCOMPARE(url.path(), QStringLiteral("/products/a/b.zip"));
    }
};

QTEST_APPLESS_MAIN(OssTest)
#include "test_oss.moc"
