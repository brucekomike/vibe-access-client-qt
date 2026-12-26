#include "appcontroller.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("VibeAccess"));
    QCoreApplication::setApplicationName(QStringLiteral("VibeAccess"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Vibe Access desktop client"));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption installOption(
        QStringLiteral("install"),
        QStringLiteral("Auto-install the given product ID once brand and catalog are loaded."),
        QStringLiteral("product-id"));
    const QCommandLineOption bootstrapOption(
        QStringLiteral("bootstrap"),
        QStringLiteral("Override the bootstrap brand.json URL for this launch (non-persistent)."),
        QStringLiteral("url"));
    const QCommandLineOption quitAfterOption(
        QStringLiteral("quit-after-install"),
        QStringLiteral("Exit with code 0 on success or 1 on failure after --install finishes."));

    parser.addOption(installOption);
    parser.addOption(bootstrapOption);
    parser.addOption(quitAfterOption);
    parser.process(app);

    // Declared before the engine so it outlives QML objects that reference it.
    vibe::AppController controller;

    if (parser.isSet(bootstrapOption)) {
        controller.setRuntimeBootstrapOverride(parser.value(bootstrapOption));
    }
    if (parser.isSet(installOption)) {
        controller.queueInstall(parser.value(installOption), parser.isSet(quitAfterOption));
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("VibeAccess"), QStringLiteral("Main"));

    controller.start();
    return app.exec();
}
