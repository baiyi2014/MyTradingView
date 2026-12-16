#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QScreen>

#include "chart/ChartLink.h"
#include "data/MarketDataHub.h"
#include "services/AlertManager.h"
#include "services/LanguageManager.h"
#include "services/WatchlistModel.h"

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

    auto *languageManager = new LanguageManager(&engine, &engine);
    engine.rootContext()->setContextProperty(QStringLiteral("LanguageManager"), languageManager);

    auto *marketDataHub = new MarketDataHub(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("MarketDataHub"), marketDataHub);

    auto *chartLink = new ChartLink(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("ChartLink"), chartLink);

    auto *watchlist = new WatchlistModel(marketDataHub, &engine);
    engine.rootContext()->setContextProperty(QStringLiteral("Watchlist"), watchlist);

    auto *alerts = new AlertManager(marketDataHub, &engine);
    engine.rootContext()->setContextProperty(QStringLiteral("Alerts"), alerts);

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
