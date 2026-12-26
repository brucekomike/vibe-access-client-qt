#include "catalog.h"

#include <QTest>

using namespace vibe;

namespace {

const char *kSha = "3a7bd3e2360a3d80c7e0f3e3b1f1a7c2d0e9b8a7f6e5d4c3b2a1908172635445";

QByteArray catalogJson(int schemaVersion, const QString &sha)
{
    return QStringLiteral(R"({
        "schemaVersion": %1,
        "generatedAt": "2026-11-04T03:00:00Z",
        "vendor": {"id": "com.example", "name": "Example Corp"},
        "products": [{
            "id": "com.example.editor", "name": "Example Editor", "description": "Text editor",
            "channels": {"stable": {
                "version": "1.2.0", "releasedAt": "2026-10-30T12:00:00Z",
                "artifacts": {"darwin-arm64": {
                    "key": "products/com.example.editor/1.2.0/darwin-arm64/Editor-1.2.0.zip",
                    "size": 48213311, "sha256": "%2", "kind": "zip",
                    "install": {"type": "app-bundle", "name": "Editor.app"}, "futureField": true
                }}
            }}
        }]
    })").arg(schemaVersion).arg(sha).toUtf8();
}

}  // namespace

class CatalogTest : public QObject {
    Q_OBJECT

private slots:
    void parsesProductsAndArtifacts()
    {
        QString error;
        const auto catalog = parseCatalog(catalogJson(1, QLatin1StringView(kSha)), &error);
        QVERIFY2(catalog.has_value(), qPrintable(error));
        QCOMPARE(catalog->vendorName, QStringLiteral("Example Corp"));
        const ProductInfo *product = catalog->findProduct(QStringLiteral("com.example.editor"));
        QVERIFY(product != nullptr);
        const ChannelInfo channel = product->channels.value(QStringLiteral("stable"));
        QCOMPARE(channel.version, QStringLiteral("1.2.0"));
        QCOMPARE(channel.artifacts.value(QStringLiteral("darwin-arm64")).size, 48213311);
    }

    void rejectsHigherSchemaVersion()
    {
        QVERIFY(!parseCatalog(catalogJson(2, QLatin1StringView(kSha))).has_value());
    }

    void dropsArtifactsWithBadDigest()
    {
        const auto catalog = parseCatalog(catalogJson(1, QStringLiteral("ABC")));
        QVERIFY(catalog.has_value());
        const ChannelInfo channel = catalog->findProduct(QStringLiteral("com.example.editor"))
                                        ->channels.value(QStringLiteral("stable"));
        QVERIFY(channel.artifacts.isEmpty());
    }

    void parsesCatalogWithUtf8Bom()
    {
        QByteArray withBom("\xEF\xBB\xBF");
        withBom.append(catalogJson(1, QLatin1StringView(kSha)));
        QString error;
        const auto catalog = parseCatalog(withBom, &error);
        QVERIFY2(catalog.has_value(), qPrintable(error));
        QVERIFY(catalog->findProduct(QStringLiteral("com.example.editor")) != nullptr);
    }

    void parsesInstallArgs()
    {
        const QByteArray json =
            QStringLiteral(
                "{\"schemaVersion\":1,\"products\":[{\"id\":\"com.example.winapp\",\"name\":\"WinApp\","
                "\"channels\":{\"stable\":{\"version\":\"2.0.0\",\"artifacts\":{\"windows-x64\":{"
                "\"size\":1234,\"sha256\":\"%1\",\"kind\":\"exe\","
                "\"install\":{\"type\":\"exe-silent\",\"args\":[\"/VERYSILENT\",\"/NORESTART\"]},"
                "\"sources\":[{\"kind\":\"direct\",\"url\":\"https://example.com/setup.exe\"}]}}}}}]}")
                .arg(QLatin1StringView(kSha))
                .toUtf8();
        QString error;
        const auto catalog = parseCatalog(json, &error);
        QVERIFY2(catalog.has_value(), qPrintable(error));
        const ArtifactInfo artifact = catalog->findProduct(QStringLiteral("com.example.winapp"))
                                          ->channels.value(QStringLiteral("stable"))
                                          .artifacts.value(QStringLiteral("windows-x64"));
        QCOMPARE(artifact.installType, QStringLiteral("exe-silent"));
        QCOMPARE(artifact.installArgs, (QStringList{QStringLiteral("/VERYSILENT"), QStringLiteral("/NORESTART")}));
    }
};

QTEST_APPLESS_MAIN(CatalogTest)
#include "test_catalog.moc"
