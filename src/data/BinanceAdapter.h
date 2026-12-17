#pragma once

#include <QHash>
#include <QNetworkAccessManager>
#include <QSet>
#include <QTimer>
#include <QVariantMap>
#include <QWebSocket>

#include "IDataSource.h"

// Binance 公开行情：REST 拉取历史 K 线，WebSocket 订阅实时 K 线与自选报价。
// 使用 data-api / data-stream 的公开行情域名，无需 API Key。
class BinanceAdapter : public IDataSource
{
    Q_OBJECT

public:
    explicit BinanceAdapter(QObject *parent = nullptr);
    ~BinanceAdapter() override;

    QString id() const override { return QStringLiteral("binance"); }
    void fetchHistory(const SeriesKey &key, int limit) override;
    void subscribe(const SeriesKey &key) override;
    void unsubscribe(const SeriesKey &key) override;
    void setTickerSymbols(const QStringList &symbols);

    // 从指定开盘时间起补拉 K 线，用于重连后回补 WebSocket 断开期间的缺口。
    void fetchGap(const SeriesKey &key, qint64 fromOpenTime, int limit);

    // REST 校验交易对是否存在（不存在时 Binance 返回 HTTP 400）。
    void checkSymbol(const QString &symbol);

signals:
    void tickerUpdated(const QString &symbol, const QVariantMap &quote);
    void gapReady(const SeriesKey &key, const QVector<Candle> &candles);
    void gapFailed(const SeriesKey &key);
    void symbolChecked(const QString &symbol, bool valid);

private:
    static QString toBinanceInterval(const QString &interval);
    static QString streamName(const SeriesKey &key);

    void rebuildSocket();
    void scheduleReconnect();
    void setOnline(bool online);
    void sendStreamCommand(const QString &method, const QStringList &streams);

    void onConnected();
    void onDisconnected();
    void onTextMessage(const QString &message);
    void onSocketError();

    QNetworkAccessManager m_network;
    QWebSocket m_socket;
    QHash<QString, SeriesKey> m_streams; // stream 名称 -> 序列标识
    QSet<QString> m_tickerSymbols;       // 自选报价订阅（大写品种）
    QTimer m_reconnectTimer;
    int m_reconnectDelay = 3000;
    int m_requestId = 0;
    bool m_online = false;
    bool m_connected = false;
    bool m_manualClose = false;
};
