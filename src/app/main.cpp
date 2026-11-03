#include "appcontroller.h"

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
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    // Declared before the engine so it outlives QML objects that reference it.
    vibe::AppController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("VibeAccess"), QStringLiteral("Main"));

    controller.start();
    return app.exec();
}
