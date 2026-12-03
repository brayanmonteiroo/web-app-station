// SPDX-License-Identifier: MIT
#include "AppController.h"
#include "LocaleService.h"

#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>

namespace {

QStringList iconCandidatePaths()
{
    QStringList roots;
    if (qEnvironmentVariableIsSet("APPDIR")) {
        roots << QDir(qEnvironmentVariable("APPDIR")).filePath(
            QStringLiteral("usr/share/icons"));
    }
    roots << QDir::cleanPath(
        QDir(QCoreApplication::applicationDirPath())
            .filePath(QStringLiteral("../share/icons")));

    QStringList out;
    const QStringList relative = {
        QStringLiteral("hicolor/256x256/apps/org.kde.webappstation.png"),
        QStringLiteral("hicolor/48x48/apps/org.kde.webappstation.png"),
        QStringLiteral("hicolor/scalable/apps/org.kde.webappstation.svg"),
    };
    for (const QString &root : roots) {
        for (const QString &rel : relative) {
            out << QDir(root).filePath(rel);
        }
    }
    out << QStandardPaths::locate(
        QStandardPaths::GenericDataLocation,
        QStringLiteral(
            "icons/hicolor/256x256/apps/org.kde.webappstation.png"));
    out << QStandardPaths::locate(
        QStandardPaths::GenericDataLocation,
        QStringLiteral(
            "icons/hicolor/scalable/apps/org.kde.webappstation.svg"));
    out.removeAll(QString());
    return out;
}

QString bundledAppIconPath()
{
    // Preferir PNG: evita dlopen de libQt6Svg no boot (SEGV se ELF corrompido).
    for (const QString &path : iconCandidatePaths()) {
        if (QFile::exists(path)) {
            return path;
        }
    }
    return {};
}

QIcon applicationIcon()
{
    // 1) PNG empacotado no binário (sempre disponível).
    const QIcon embedded(QStringLiteral(":/icons/org.kde.webappstation.png"));
    if (!embedded.isNull()) {
        return embedded;
    }
    // 2) Ficheiro no AppDir / prefixo de install.
    const QString path = bundledAppIconPath();
    if (!path.isEmpty()) {
        return QIcon(path);
    }
    // 3) Tema do sistema.
    return QIcon::fromTheme(
        QStringLiteral("org.kde.webappstation"),
        QIcon::fromTheme(QStringLiteral("applications-internet")));
}

void prependAppDirIconThemePath()
{
    if (!qEnvironmentVariableIsSet("APPDIR")) {
        return;
    }
    const QString appIcons = QDir(qEnvironmentVariable("APPDIR"))
                                 .filePath(QStringLiteral("usr/share/icons"));
    if (!QDir(appIcons).exists()) {
        return;
    }
    QStringList paths = QIcon::themeSearchPaths();
    if (!paths.contains(appIcons)) {
        paths.prepend(appIcons);
        QIcon::setThemeSearchPaths(paths);
    }
}

} // namespace

int main(int argc, char *argv[])
{
    // Preferência de idioma antes do domínio KI18n / QApplication i18n.
    LocaleService::applyFromConfigEarly();

    // Wayland app_id ↔ .desktop (antes do QApplication, exigência Qt).
    QGuiApplication::setDesktopFileName(
        QStringLiteral("org.kde.webappstation"));

    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("webappstation");
    LocaleService::finishI18nSetup();

    prependAppDirIconThemePath();

    KAboutData about(
        QStringLiteral("webappstation"),
        i18n("Estação de Aplicativos Web"),
        QStringLiteral(WEBAPPSTATION_VERSION),
        i18n("Execute sites como se fossem aplicativos"),
        KAboutLicense::MIT,
        i18n("© 2026 Brayan Monteiro"));
    about.addAuthor(QStringLiteral("Brayan Monteiro"), QString(),
                    QStringLiteral("https://github.com/brayanmonteiroo"));
    about.setHomepage(
        QStringLiteral("https://github.com/brayanmonteiroo/web-app-station"));
    about.setDesktopFileName(QStringLiteral("org.kde.webappstation"));
    KAboutData::setApplicationData(about);
    // setApplicationData pode reaplicar o nome; reforça o app_id Wayland.
    QGuiApplication::setDesktopFileName(
        QStringLiteral("org.kde.webappstation"));

    // Estilo único DE-agnóstico (sem org.kde.desktop / Plasma).
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    const QIcon appIcon = applicationIcon();
    QApplication::setWindowIcon(appIcon);

    QQmlApplicationEngine engine;
    auto *controller = new AppController(&app);
    // Paleta Fusion dark/light antes do QML (portal / preferência).
    controller->themeService()->apply();
    KLocalization::setupLocalizedContext(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("App"), controller);

    engine.loadFromModule("org.kde.webappstation", "Main");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }
    // Kirigami.ApplicationWindow não expõe `icon` no QML; aplica na QWindow.
    for (QObject *obj : engine.rootObjects()) {
        if (auto *win = qobject_cast<QQuickWindow *>(obj)) {
            win->setIcon(appIcon);
        }
    }

    return app.exec();
}
