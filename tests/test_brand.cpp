#include "brand.h"
#include "fixtures.h"

#include <QTest>

using namespace vibe;

class BrandTest : public QObject {
    Q_OBJECT

private slots:
    void parsesFullDocument()
    {
        QString error;
        const auto brand = BrandDocument::parse(kBrandFullJson, &error);
        QVERIFY2(brand.has_value(), qPrintable(error));
        QCOMPARE(brand->name, QStringLiteral("Example Software Center"));
        QCOMPARE(brand->colors.primary, QStringLiteral("#0A84FF"));
        QCOMPARE(brand->colors.background, QStringLiteral("#FFFFFF"));
        QCOMPARE(brand->logoUrl, QStringLiteral("https://cdn.example.com/brand/v1/assets/logo.svg"));
        QVERIFY(brand->iconUrl.isEmpty());
        QCOMPARE(brand->accountUrl, QStringLiteral("https://account.example.com"));
        QCOMPARE(brand->supportEmail, QStringLiteral("support@example.com"));
    }

    void rejectsUnknownSchemaVersion()
    {
        QString error;
        QVERIFY(!BrandDocument::parse(kBrandSchema2Json, &error).has_value());
        QVERIFY(!error.isEmpty());
    }

    void requiresValidPrimaryColor()
    {
        QVERIFY(!BrandDocument::parse(kBrandNoPrimaryJson).has_value());
        QVERIFY(!BrandDocument::parse(kBrandBadPrimaryJson).has_value());
        QVERIFY(!BrandDocument::parse(kBrandBadLengthJson).has_value());
    }

    void rejectsGarbage()
    {
        QVERIFY(!BrandDocument::parse("not json").has_value());
    }

    void defaultsAreUsable()
    {
        const BrandDocument defaults = BrandDocument::defaults();
        QVERIFY(isValidHexColor(defaults.colors.primary));
        QVERIFY(!defaults.name.isEmpty());
    }

    void parsesDocumentWithUtf8Bom()
    {
        QByteArray withBom("\xEF\xBB\xBF");
        withBom.append(kBrandFullJson);
        QString error;
        const auto brand = BrandDocument::parse(withBom, &error);
        QVERIFY2(brand.has_value(), qPrintable(error));
        QCOMPARE(brand->name, QStringLiteral("Example Software Center"));
    }
};

QTEST_APPLESS_MAIN(BrandTest)
#include "test_brand.moc"
