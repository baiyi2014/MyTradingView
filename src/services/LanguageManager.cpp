#include "LanguageManager.h"

#include <QCoreApplication>
#include <QLocale>
#include <QQmlEngine>
#include <QSettings>
#include <QDebug>

namespace {
constexpr auto kSettingsKey = "ui/language";
constexpr auto kSystem = "system";
constexpr auto kChinese = "zh_CN";
constexpr auto kEnglish = "en_US";
} // namespace

LanguageManager::LanguageManager(QQmlEngine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    m_language = QSettings().value(kSettingsKey, QString::fromLatin1(kSystem)).toString();
    apply();
}

void LanguageManager::setLanguage(const QString &language)
{
    const QString normalized = normalize(language);
    if (normalized == m_language) {
        return;
    }
    m_language = normalized;
    apply();
}

void LanguageManager::apply()
{
    if (m_translatorInstalled) {
        QCoreApplication::removeTranslator(&m_translator);
        m_translatorInstalled = false;
    }

    m_effective = resolveEffective(m_language);

    // 源语言为中文，英文界面需要安装翻译。
    if (m_effective == QLatin1String(kEnglish)) {
        if (m_translator.load(QStringLiteral(":/i18n/app_en_US.qm"))) {
            QCoreApplication::installTranslator(&m_translator);
            m_translatorInstalled = true;
        } else {
            qWarning() << "LanguageManager: 无法加载英文翻译资源 :/i18n/app_en_US.qm";
        }
    }

    QSettings().setValue(kSettingsKey, m_language);

    if (m_engine) {
        m_engine->retranslate();
    }
    emit languageChanged();
}

QString LanguageManager::normalize(const QString &language)
{
    if (language == QLatin1String(kChinese) || language == QLatin1String(kEnglish)) {
        return language;
    }
    return QString::fromLatin1(kSystem);
}

QString LanguageManager::resolveEffective(const QString &language)
{
    if (language != QLatin1String(kSystem)) {
        return language;
    }
    return QLocale::system().language() == QLocale::Chinese ? QString::fromLatin1(kChinese)
                                                            : QString::fromLatin1(kEnglish);
}
