#include "applocale.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace vibe;

class AppLocaleTest : public QObject {
    Q_OBJECT

private slots:
    void englishAndChineseTablesHaveIdenticalNonEmptyKeys()
    {
        const QHash<QString, QString> en = AppLocale::tableFor(QStringLiteral("en"));
        const QHash<QString, QString> zh = AppLocale::tableFor(QStringLiteral("zh-CN"));

        QVERIFY(!en.isEmpty());
        QCOMPARE(en.size(), zh.size());

        for (auto it = en.constBegin(); it != en.constEnd(); ++it) {
            QVERIFY2(!it.value().isEmpty(), qPrintable(QStringLiteral("Empty EN value for key: ") + it.key()));
            QVERIFY2(zh.contains(it.key()), qPrintable(QStringLiteral("Missing zh-CN key: ") + it.key()));
            QVERIFY2(!zh.value(it.key()).isEmpty(),
                     qPrintable(QStringLiteral("Empty zh-CN value for key: ") + it.key()));
        }
    }

    void liveToggleAndPersistenceIgnoreEnvVars()
    {
        qputenv("LC_ALL", "zh_CN.UTF-8");
        qputenv("LANG", "zh_CN.UTF-8");

        QTemporaryDir dir;
        const QString iniPath = dir.filePath(QStringLiteral("locale.ini"));
        QSettings settings(iniPath, QSettings::IniFormat);

        AppLocale locale(&settings);
        // Must default to "en" even when LC_ALL/LANG point to zh_CN.UTF-8.
        QCOMPARE(locale.language(), QStringLiteral("en"));
        QCOMPARE(locale.isChinese(), false);
        QCOMPARE(locale.t(QStringLiteral("btnDownloadOptions")), QStringLiteral("Download Options"));

        QSignalSpy spy(&locale, &AppLocale::languageChanged);
        locale.toggle();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(locale.language(), QStringLiteral("zh-CN"));
        QCOMPARE(locale.isChinese(), true);
        QCOMPARE(locale.t(QStringLiteral("btnDownloadOptions")), QStringLiteral("下载选项"));
        QCOMPARE(locale.strings().value(QStringLiteral("btnInstall")).toString(), QStringLiteral("安装"));
        settings.sync();

        // Persistence round-trip.
        QSettings reloadedSettings(iniPath, QSettings::IniFormat);
        AppLocale reloaded(&reloadedSettings);
        QCOMPARE(reloaded.language(), QStringLiteral("zh-CN"));
        QCOMPARE(reloaded.t(QStringLiteral("btnBrowser")), QStringLiteral("浏览器下载"));

        reloaded.toggle();
        QCOMPARE(reloaded.language(), QStringLiteral("en"));
        QCOMPARE(reloaded.t(QStringLiteral("btnBrowser")), QStringLiteral("Browser"));
    }

    void formatReplacesPlaceholders()
    {
        AppLocale locale;
        QCOMPARE(locale.format(QStringLiteral("statusInstalled"), {QStringLiteral("Qing Synth")}),
                 QStringLiteral("Installed Qing Synth"));
        locale.setLanguage(QStringLiteral("zh-CN"));
        QCOMPARE(locale.format(QStringLiteral("statusInstalled"), {QStringLiteral("Qing Synth")}),
                 QStringLiteral("已安装 Qing Synth"));
    }
};

QTEST_APPLESS_MAIN(AppLocaleTest)
#include "test_applocale.moc"
