#include "semver.h"

#include <QTest>

using namespace vibe;

class SemVerTest : public QObject {
    Q_OBJECT

private slots:
    void parsesValidVersions()
    {
        QVERIFY(parseSemVer(QStringLiteral("1.2.3")).has_value());
        QVERIFY(parseSemVer(QStringLiteral("1.0.0-alpha.1+build.5")).has_value());
        QVERIFY(!parseSemVer(QStringLiteral("1.2")).has_value());
        QVERIFY(!parseSemVer(QStringLiteral("01.2.3")).has_value());
        QVERIFY(!parseSemVer(QStringLiteral("1.2.3-")).has_value());
        QVERIFY(!parseSemVer(QStringLiteral(" 1.2.3")).has_value());
    }

    void comparesNumericCore()
    {
        QCOMPARE(compareVersionStrings(QStringLiteral("1.10.0"), QStringLiteral("1.9.0")), 1);
        QCOMPARE(compareVersionStrings(QStringLiteral("2.0.0"), QStringLiteral("10.0.0")), -1);
        QCOMPARE(compareVersionStrings(QStringLiteral("1.2.3"), QStringLiteral("1.2.3")), 0);
    }

    void prereleaseHasLowerPrecedence()
    {
        QCOMPARE(compareVersionStrings(QStringLiteral("1.0.0"), QStringLiteral("1.0.0-rc.1")), 1);
        QCOMPARE(compareVersionStrings(QStringLiteral("1.0.0-alpha"), QStringLiteral("1.0.0")), -1);
    }

    void followsSemVerSpecOrdering()
    {
        // Ordering example from SemVer 2.0.0, section 11.
        const QStringList ordered = {
            QStringLiteral("1.0.0-alpha"),
            QStringLiteral("1.0.0-alpha.1"),
            QStringLiteral("1.0.0-alpha.beta"),
            QStringLiteral("1.0.0-beta"),
            QStringLiteral("1.0.0-beta.2"),
            QStringLiteral("1.0.0-beta.11"),
            QStringLiteral("1.0.0-rc.1"),
            QStringLiteral("1.0.0"),
        };
        for (qsizetype i = 0; i + 1 < ordered.size(); ++i) {
            QCOMPARE(compareVersionStrings(ordered.at(i), ordered.at(i + 1)), -1);
            QCOMPARE(compareVersionStrings(ordered.at(i + 1), ordered.at(i)), 1);
        }
    }

    void ignoresBuildMetadata()
    {
        QCOMPARE(compareVersionStrings(QStringLiteral("1.0.0+a"), QStringLiteral("1.0.0+b")), 0);
    }

    void invalidInputIsNotComparable()
    {
        QVERIFY(!compareVersionStrings(QStringLiteral("nope"), QStringLiteral("1.0.0")).has_value());
    }
};

QTEST_APPLESS_MAIN(SemVerTest)
#include "test_semver.moc"
