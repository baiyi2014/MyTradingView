#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QScreen>

#include "services/LanguageManager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("MyTradingView"));
    QGuiApplication::setApplicationName(QStringLiteral("MyTradingView"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    QFont appFont(QStringLiteral("Microsoft YaHei UI"));
    appFont.setPixelSize(13);
    QGuiApplication::setFont(appFont);

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;

    LanguageManager languageManager(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("LanguageManager"), &languageManager);

    const QRect available = QGuiApplication::primaryScreen()->availableGeometry();
    engine.rootContext()->setContextProperty(QStringLiteral("initialWindowWidth"),
                                             qMin(1440, available.width() - 40));
    engine.rootContext()->setContextProperty(QStringLiteral("initialWindowHeight"),
                                             qMin(900, available.height() - 60));

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.loadFromModule("MyTradingView", "Main");

    return app.exec();
}
