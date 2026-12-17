// SPDX-License-Identifier: MIT
#include "ProfileService.h"

#include "LocaleService.h"
#include "Paths.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTextStream>

namespace {

QString firefoxAcceptLanguages()
{
    // Preferir locale da sessão (antes do override da UI da Estação).
    const QString underscored = LocaleService::hostLocaleBcp47();
    if (underscored.isEmpty()) {
        return QStringLiteral("en-US, en");
    }
    QString bcp47 = underscored;
    bcp47.replace(QLatin1Char('_'), QLatin1Char('-'));
    const QString primary = bcp47.section(QLatin1Char('-'), 0, 0);
    if (primary.compare(QLatin1String("en"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("en-US, en");
    }
    return QStringLiteral("%1, %2, en-US, en").arg(bcp47, primary);
}

void writeFirefoxUserJs(const QString &profilePath)
{
    const QString userJs =
        QDir(profilePath).filePath(QStringLiteral("user.js"));
    QFile f(userJs);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }
    const QString underscored = LocaleService::hostLocaleBcp47();
    QString requested = underscored;
    requested.replace(QLatin1Char('_'), QLatin1Char('-'));
    const QString accept = firefoxAcceptLanguages();

    QTextStream out(&f);
    out << "// Web App Station Firefox profile defaults\n"
        << "user_pref(\"browser.tabs.inTitlebar\", 0);\n"
        << "user_pref(\"toolkit.legacyUserProfileCustomizations.stylesheets\", true);\n"
        << "user_pref(\"browser.tabs.warnOnClose\", false);\n"
        << "user_pref(\"browser.shell.checkDefaultBrowser\", false);\n"
        << "user_pref(\"browser.sessionstore.resume_from_crash\", false);\n"
        // Idioma do Firefox + Accept-Language (WhatsApp Web, etc.):
        // segue o locale da sessão, NÃO o idioma da UI da Estação.
        << "user_pref(\"intl.regional_prefs.use_os_locales\", true);\n";
    if (requested.isEmpty()) {
        // String vazia = usar locale do SO (documentação Mozilla).
        out << "user_pref(\"intl.locale.requested\", \"\");\n";
    } else {
        out << "user_pref(\"intl.locale.requested\", \"" << requested
            << "\");\n";
    }
    out << "user_pref(\"intl.accept_languages\", \"" << accept << "\");\n"
        // Como o Mint: links _blank abrem noutra janela do mesmo Web App.
        // (Firefox não manda para o browser padrão sem extensão assinada.)
        << "user_pref(\"browser.link.open_newwindow\", 2);\n"
        << "user_pref(\"browser.translations.automaticallyPopup\", false);\n";
}

void writeFirefoxXulStore(const QString &profilePath, bool startMaximized)
{
    if (!startMaximized) {
        return;
    }
    const QString path =
        QDir(profilePath).filePath(QStringLiteral("xulstore.json"));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }
    // Firefox ignora --start-maximized (flag do Chromium). Persistimos o
    // sizemode no perfil, como as SSB costumam fazer.
    f.write(
        "{\n"
        "  \"chrome://browser/content/browser.xhtml\": {\n"
        "    \"main-window\": {\n"
        "      \"sizemode\": \"maximized\"\n"
        "    }\n"
        "  },\n"
        "  \"chrome://browser/content/browser.xul\": {\n"
        "    \"main-window\": {\n"
        "      \"sizemode\": \"maximized\"\n"
        "    }\n"
        "  }\n"
        "}\n");
}

/**
 * Chromium/Wayland costuma ignorar --start-maximized. Grava
 * {userDataDir}/Default/Preferences com maximized=true (merge).
 * Vale para perfil isolado e para o perfil compartilhado do browser.
 */
void writeChromiumMaximizedPreferences(const QString &userDataDir)
{
    if (userDataDir.isEmpty()) {
        return;
    }
    const QString defaultDir =
        QDir(userDataDir).filePath(QStringLiteral("Default"));
    QDir().mkpath(defaultDir);
    const QString path =
        QDir(defaultDir).filePath(QStringLiteral("Preferences"));

    QByteArray raw;
    if (QFile::exists(path)) {
        QFile in(path);
        if (in.open(QIODevice::ReadOnly)) {
            raw = in.readAll();
        }
    }
    if (raw.trimmed().isEmpty()) {
        raw = QByteArrayLiteral("{}");
    }

    QJsonParseError err{};
    QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        doc = QJsonDocument(QJsonObject{});
    }

    QJsonObject root = doc.object();
    QJsonObject browser = root.value(QStringLiteral("browser")).toObject();

    auto setMaximized = [](QJsonObject placement) {
        placement.insert(QStringLiteral("maximized"), true);
        return placement;
    };

    browser.insert(
        QStringLiteral("window_placement"),
        setMaximized(browser.value(QStringLiteral("window_placement")).toObject()));
    browser.insert(
        QStringLiteral("window_placement_popup"),
        setMaximized(
            browser.value(QStringLiteral("window_placement_popup")).toObject()));
    root.insert(QStringLiteral("browser"), browser);

    QFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

} // namespace

QString ProfileService::installWindowIcon(const QString &codename,
                                          const QString &sourceIcon)
{
    const QString themeName = Paths::windowIconThemeName(codename);
    if (codename.isEmpty()) {
        return sourceIcon;
    }

    QString source = sourceIcon;
    if (source.isEmpty() || source == QStringLiteral("org.kde.webappstation")) {
        return themeName;
    }

    // Nome de tema sem path: só curto-circuita se for o ícone DESTE app
    // (regravar o .desktop sem ficheiro novo). Outro WebApp-* ou path → instalar.
    if (!source.contains(QLatin1Char('/'))
        && source == themeName) {
        return themeName;
    }
    if (!source.contains(QLatin1Char('/'))
        && source.startsWith(QStringLiteral("WebApp-"))) {
        // Referência a outro tema: tenta o PNG hicolor correspondente.
        const QString fromTheme = Paths::hicolorIconPath(source);
        if (QFileInfo::exists(fromTheme)) {
            source = fromTheme;
        } else {
            return source;
        }
    }

    if (!QFileInfo::exists(source)) {
        return sourceIcon;
    }

    const QString dest = Paths::hicolorAppIconPath(codename);
    QDir().mkpath(QFileInfo(dest).absolutePath());
    QFile::remove(dest);

    QImage image(source);
    if (!image.isNull()) {
        if (image.width() != 256 || image.height() != 256) {
            image = image.scaled(256, 256, Qt::KeepAspectRatio,
                                 Qt::SmoothTransformation);
        }
        if (!image.save(dest, "PNG")) {
            QFile::copy(source, dest);
        }
    } else if (!QFile::copy(source, dest)) {
        return sourceIcon;
    }

    QFile::setPermissions(dest,
                          QFileDevice::ReadOwner | QFileDevice::WriteOwner
                              | QFileDevice::ReadGroup | QFileDevice::ReadOther);

    // Cópia legível também no diretório interno (Firefox XAPP_FORCE_GTKWINDOW_ICON).
    Paths::ensureUserDirs();
    const QString iceCopy =
        QDir(Paths::iconsDir()).filePath(themeName + QStringLiteral(".png"));
    QFile::remove(iceCopy);
    QFile::copy(dest, iceCopy);
    QFile::setPermissions(iceCopy,
                          QFileDevice::ReadOwner | QFileDevice::WriteOwner
                              | QFileDevice::ReadGroup | QFileDevice::ReadOther);

    return themeName;
}

bool ProfileService::installIconThemeAlias(const QString &themeName,
                                           const QString &sourcePngPath)
{
    if (themeName.isEmpty() || themeName.contains(QLatin1Char('/'))
        || !QFileInfo::exists(sourcePngPath)) {
        return false;
    }
    const QString dest = Paths::hicolorIconPath(themeName);
    if (QFileInfo(dest).canonicalFilePath()
        == QFileInfo(sourcePngPath).canonicalFilePath()) {
        return true;
    }
    QDir().mkpath(QFileInfo(dest).absolutePath());
    QFile::remove(dest);
    if (!QFile::copy(sourcePngPath, dest)) {
        return false;
    }
    QFile::setPermissions(dest,
                          QFileDevice::ReadOwner | QFileDevice::WriteOwner
                              | QFileDevice::ReadGroup | QFileDevice::ReadOther);
    return true;
}

void ProfileService::removeThemeIcon(const QString &themeName)
{
    if (themeName.isEmpty() || themeName.contains(QLatin1Char('/'))) {
        return;
    }
    // Não apaga o WebApp-* canônico aqui — deleteProfiles cuida disso.
    if (themeName.startsWith(QStringLiteral("WebApp-"))) {
        return;
    }
    QFile::remove(Paths::hicolorIconPath(themeName));
}

void ProfileService::ensureChromiumProfile(const QString &profilePath,
                                           bool startMaximized)
{
    if (profilePath.isEmpty()) {
        return;
    }
    QDir().mkpath(profilePath);
    if (startMaximized) {
        writeChromiumMaximizedPreferences(profilePath);
    }
}

QString ProfileService::chromiumSharedUserDataDir(const QString &browserName,
                                                  const QString &execPath)
{
    const QString name = browserName.toLower();
    const QString exec = execPath.toLower();
    const QString home = QDir::homePath();
    const QString config =
        QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);

    // Flatpak (path do export ou .var/app).
    if (exec.contains(QStringLiteral("com.google.chrome"))) {
        return home
            + QStringLiteral(
                "/.var/app/com.google.Chrome/config/google-chrome");
    }
    if (exec.contains(QStringLiteral("org.chromium.chromium"))) {
        return home
            + QStringLiteral(
                "/.var/app/org.chromium.Chromium/config/chromium");
    }
    if (exec.contains(QStringLiteral("com.brave.browser"))) {
        return home
            + QStringLiteral(
                "/.var/app/com.brave.Browser/config/BraveSoftware/"
                "Brave-Browser");
    }
    if (exec.contains(QStringLiteral("com.microsoft.edge"))) {
        return home
            + QStringLiteral(
                "/.var/app/com.microsoft.Edge/config/microsoft-edge");
    }
    if (exec.contains(QStringLiteral("com.vivaldi.vivaldi"))) {
        return home
            + QStringLiteral("/.var/app/com.vivaldi.Vivaldi/config/vivaldi");
    }

    if (name.contains(QStringLiteral("brave"))) {
        return config
            + QStringLiteral("/BraveSoftware/Brave-Browser");
    }
    if (name.contains(QStringLiteral("edge"))) {
        return config + QStringLiteral("/microsoft-edge");
    }
    if (name.contains(QStringLiteral("vivaldi"))) {
        return config + QStringLiteral("/vivaldi");
    }
    if (name.contains(QStringLiteral("chromium"))
        || exec.contains(QStringLiteral("chromium"))) {
        return config + QStringLiteral("/chromium");
    }
    // Chrome / google-chrome-* e fallback.
    return config + QStringLiteral("/google-chrome");
}

void ProfileService::ensureChromiumMaximized(const QString &userDataDir)
{
    writeChromiumMaximizedPreferences(userDataDir);
}

void ProfileService::ensureFirefoxProfile(const QString &profilePath,
                                          bool navbar,
                                          bool startMaximized)
{
    QDir().mkpath(profilePath);
    const QString templateDir = Paths::firefoxProfileTemplateDir();
    if (QDir(templateDir).exists()) {
        QDir src(templateDir);
        const auto entries =
            src.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &info : entries) {
            const QString dest = QDir(profilePath).filePath(info.fileName());
            if (info.isDir()) {
                QDir().mkpath(dest);
                // Copia chrome/userChrome.css do template se ainda não existir
                // (será sobrescrito abaixo conforme navbar).
                if (info.fileName() == QStringLiteral("chrome")) {
                    QDir chromeSrc(info.absoluteFilePath());
                    for (const QFileInfo &c :
                         chromeSrc.entryInfoList(QDir::Files)) {
                        const QString cdest =
                            QDir(dest).filePath(c.fileName());
                        if (!QFileInfo::exists(cdest)) {
                            QFile::copy(c.absoluteFilePath(), cdest);
                        }
                    }
                }
            } else if (!QFileInfo::exists(dest)
                       && info.fileName() != QStringLiteral("user.js")) {
                QFile::copy(info.absoluteFilePath(), dest);
            }
        }
        QDir().mkpath(QDir(profilePath).filePath(QStringLiteral("chrome")));
    } else {
        QDir().mkpath(QDir(profilePath).filePath(QStringLiteral("chrome")));
    }

    // Sempre regrava: perfis antigos precisam do inTitlebar=0.
    writeFirefoxUserJs(profilePath);
    writeFirefoxXulStore(profilePath, startMaximized);

    const QString chromeCss =
        QDir(profilePath).filePath(QStringLiteral("chrome/userChrome.css"));
    if (navbar) {
        const QString srcCss = Paths::firefoxNavbarCssPath();
        if (QFileInfo::exists(srcCss)) {
            QFile::remove(chromeCss);
            QFile::copy(srcCss, chromeCss);
        } else {
            QFile f(chromeCss);
            if (f.open(QIODevice::WriteOnly | QIODevice::Text
                       | QIODevice::Truncate)) {
                f.write(
                    "#nav-bar, #TabsToolbar, #PersonalToolbar { visibility: "
                    "visible !important; }\n");
            }
        }
    } else {
        QFile f(chromeCss);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text
                   | QIODevice::Truncate)) {
            f.write(
                "/* Moldura nativa via browser.tabs.inTitlebar=0 */\n"
                "#nav-bar, #TabsToolbar, #PersonalToolbar { visibility: "
                "collapse !important; }\n");
        }
    }
}

void ProfileService::ensureEpiphanyProfile(const QString &profilePath,
                                           const QString &shareLink,
                                           const QString &iconPath)
{
    QDir().mkpath(profilePath);
    QFileInfo linkInfo(shareLink);
    if (!linkInfo.exists()) {
        QFile::link(profilePath, shareLink);
    }
    if (!iconPath.isEmpty() && QFileInfo::exists(iconPath)) {
        const QString dest =
            QDir(profilePath).filePath(QStringLiteral("app-icon.png"));
        QFile::remove(dest);
        QFile::copy(iconPath, dest);
    }
    const QString appMode =
        QDir(profilePath).filePath(QStringLiteral(".app"));
    if (!QFileInfo::exists(appMode)) {
        QFile f(appMode);
        if (!f.open(QIODevice::WriteOnly)) {
            return;
        }
    }
}

void ProfileService::ensureFalkonProfile(const QString &codename)
{
    const QString profilePath =
        QDir(Paths::falkonProfilesDir()).filePath(codename);
    QDir().mkpath(profilePath);
    const QString link =
        QDir::homePath()
        + QStringLiteral("/.config/falkon/profiles/") + codename;
    QDir().mkpath(QFileInfo(link).absolutePath());
    if (!QFileInfo::exists(link)) {
        QFile::link(profilePath, link);
    }
}

void ProfileService::deleteProfiles(const QString &codename)
{
    auto wipe = [](const QString &path) {
        QDir dir(path);
        if (dir.exists()) {
            dir.removeRecursively();
        }
    };

    wipe(QDir(Paths::firefoxProfilesDir()).filePath(codename));
    wipe(QDir(Paths::firefoxFlatpakProfilesDir()).filePath(codename));
    wipe(QDir(Paths::zenFlatpakProfilesDir()).filePath(codename));
    wipe(QDir(Paths::firefoxSnapProfilesDir()).filePath(codename));
    wipe(QDir(Paths::chromiumProfilesDir()).filePath(codename));
    wipe(QDir(Paths::librewolfFlatpakProfilesDir()).filePath(codename));
    wipe(QDir(Paths::waterfoxFlatpakProfilesDir()).filePath(codename));
    wipe(QDir(Paths::floorpFlatpakProfilesDir()).filePath(codename));

    QFile::remove(Paths::hicolorAppIconPath(codename));
    QFile::remove(QDir(Paths::iconsDir())
                      .filePath(Paths::windowIconThemeName(codename)
                                + QStringLiteral(".png")));

    const QString epi =
        QDir(Paths::epiphanyProfilesDir())
            .filePath(QStringLiteral("org.gnome.Epiphany.WebApp-%1")
                          .arg(codename));
    wipe(epi);
    const QString epiLink =
        QDir::homePath()
        + QStringLiteral("/.local/share/org.gnome.Epiphany.WebApp-%1")
              .arg(codename);
    QFile::remove(epiLink);

    const QString falkon =
        QDir(Paths::falkonProfilesDir()).filePath(codename);
    wipe(falkon);
    const QString falkonLink =
        QDir::homePath()
        + QStringLiteral("/.config/falkon/profiles/") + codename;
    QFile::remove(falkonLink);
}
