// SPDX-License-Identifier: MIT
#include "LocaleService.h"

#include "UiConfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QProcess>
#include <QTranslator>

static void initAppI18nResource()
{
    Q_INIT_RESOURCE(app_i18n);
}

namespace {

QByteArray g_hostLang;
QByteArray g_hostLanguage;
bool g_hostLocaleCaptured = false;
QTranslator *g_translator = nullptr;

void captureHostLocaleOnce()
{
    if (g_hostLocaleCaptured) {
        return;
    }
    g_hostLang = qgetenv("LANG");
    g_hostLanguage = qgetenv("LANGUAGE");
    g_hostLocaleCaptured = true;
}

QString normalizeCode(const QString &raw)
{
    const QString code = raw.trimmed();
    if (code == QStringLiteral("pt_BR") || code == QStringLiteral("pt-BR")
        || code == QStringLiteral("pt")) {
        return QStringLiteral("pt_BR");
    }
    if (code == QStringLiteral("en") || code == QStringLiteral("en_US")
        || code == QStringLiteral("en-US") || code == QStringLiteral("en_GB")
        || code == QStringLiteral("en-GB")) {
        return QStringLiteral("en");
    }
    if (code == QStringLiteral("system") || code.isEmpty()) {
        return QStringLiteral("system");
    }
    return QStringLiteral("system");
}

bool shouldUseEnglishForSystem()
{
    const QLocale sys = QLocale::system();
    return sys.language() != QLocale::Portuguese;
}

} // namespace

LocaleService::LocaleService(QObject *parent)
    : QObject(parent)
{
}

void LocaleService::applyFromConfigEarly()
{
    captureHostLocaleOnce();
}

QString LocaleService::hostLangEnv()
{
    captureHostLocaleOnce();
    return QString::fromLocal8Bit(g_hostLang);
}

QString LocaleService::hostLanguageEnv()
{
    captureHostLocaleOnce();
    return QString::fromLocal8Bit(g_hostLanguage);
}

QString LocaleService::hostLocaleBcp47()
{
    QString lang = hostLangEnv().trimmed();
    if (lang.isEmpty()) {
        return {};
    }
    // pt_BR.UTF-8@euro → pt_BR
    lang = lang.section(QLatin1Char('.'), 0, 0);
    lang = lang.section(QLatin1Char('@'), 0, 0);
    if (lang.isEmpty() || lang == QLatin1String("C")
        || lang == QLatin1String("POSIX")) {
        return {};
    }
    return lang;
}

void LocaleService::finishI18nSetup()
{
    initAppI18nResource();
    applyTranslator(loadLanguageCode());
}

QString LocaleService::configPath()
{
    return UiConfig::configPath();
}

QString LocaleService::loadLanguageCode()
{
    return normalizeCode(
        UiConfig::readKey(QStringLiteral("language"), QStringLiteral("system")));
}

void LocaleService::saveLanguageCode(const QString &code)
{
    UiConfig::writeKey(QStringLiteral("language"), normalizeCode(code));
}

void LocaleService::applyTranslator(const QString &code)
{
    QCoreApplication *app = QCoreApplication::instance();
    if (!app) {
        return;
    }
    if (g_translator) {
        app->removeTranslator(g_translator);
        delete g_translator;
        g_translator = nullptr;
    }

    const QString normalized = normalizeCode(code);
    const bool useEnglish = (normalized == QStringLiteral("en"))
        || (normalized == QStringLiteral("system")
            && shouldUseEnglishForSystem());

    if (!useEnglish) {
        // Textos-fonte já estão em português (pt_BR).
        return;
    }

    auto *translator = new QTranslator(app);
    if (translator->load(QStringLiteral(":/i18n/webappstation_en.qm"))) {
        app->installTranslator(translator);
        g_translator = translator;
    } else {
        delete translator;
    }
}

QString LocaleService::language() const
{
    return loadLanguageCode();
}

void LocaleService::setLanguage(const QString &code)
{
    const QString normalized = normalizeCode(code);
    if (normalized == language()) {
        return;
    }
    saveLanguageCode(normalized);
    Q_EMIT languageChanged();
    Q_EMIT restartRequired();
}

void LocaleService::restartApp()
{
    const QString appImage = QString::fromLocal8Bit(qgetenv("APPIMAGE"));
    const QString program = appImage.isEmpty()
        ? QCoreApplication::applicationFilePath()
        : appImage;

    QStringList args;
    if (appImage.isEmpty()) {
        const QStringList all = QCoreApplication::arguments();
        if (all.size() > 1) {
            args = all.mid(1);
        }
    }

    if (!QProcess::startDetached(program, args)) {
        Q_EMIT restartFailed(QCoreApplication::translate(
            "WebAppStation",
            "Não foi possível reiniciar a Estação de Aplicativos Web."));
        return;
    }
    QCoreApplication::quit();
}
