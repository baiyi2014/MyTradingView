#pragma once

#include <QObject>
#include <QTranslator>

class QQmlEngine;

// 运行时语言管理：system / zh_CN / en_US，切换后立即刷新 QML 文案。
class LanguageManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString effectiveLanguage READ effectiveLanguage NOTIFY languageChanged)

public:
    explicit LanguageManager(QQmlEngine *engine, QObject *parent = nullptr);

    QString language() const { return m_language; }
    QString effectiveLanguage() const { return m_effective; }

    void setLanguage(const QString &language);

signals:
    void languageChanged();

private:
    void apply();
    static QString normalize(const QString &language);
    static QString resolveEffective(const QString &language);

    QQmlEngine *m_engine = nullptr;
    QTranslator m_translator;
    bool m_translatorInstalled = false;
    QString m_language = QStringLiteral("system");
    QString m_effective;
};
