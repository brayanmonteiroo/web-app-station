// SPDX-License-Identifier: MIT
#include "AppController.h"
#include "LocaleService.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>

namespace {

class ThemeIconProvider : public QQuickImageProvider
{
public:
    ThemeIconProvider()
        : QQuickImageProvider(QQuickImageProvider::Pixmap)
    {
    }

    QPixmap requestPixmap(const QString &id,
                          QSize *size,
                          const QSize &requestedSize) override
    {
        const int dim = requestedSize.isValid()
            ? qMax(requestedSize.width(), requestedSize.height())
            : 64;
        QIcon icon;
        if (id == QLatin1String("org.kde.webappstation")) {
            icon = QIcon(QStringLiteral(":/icons/org.kde.webappstation.png"));
        }
        if (icon.isNull()) {
            icon = QIcon::fromTheme(id);
        }
        if (icon.isNull()) {
            icon = QIcon(QStringLiteral(":/icons/org.kde.webappstation.png"));
        }
        const QPixmap pm = icon.pixmap(dim, dim);
        if (size) {
            *size = pm.size();
        }
        return pm;
    }
};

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

void ensureUserHicolorAppIcon()
{
    const QString iconsDir =
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QStringLiteral("/icons/hicolor/256x256/apps");
    QDir().mkpath(iconsDir);
    const QString embedded = QStringLiteral(":/icons/org.kde.webappstation.png");
    for (const QString &name : {QStringLiteral("webappstation.png"),
                                QStringLiteral("org.kde.webappstation.png")}) {
        const QString dest = QDir(iconsDir).filePath(name);
        if (!QFile::exists(dest) && QFile::exists(embedded)) {
            if (QFile::copy(embedded, dest)) {
                QFile::setPermissions(
                    dest,
                    QFileDevice::ReadOwner | QFileDevice::WriteOwner
                        | QFileDevice::ReadGroup | QFileDevice::ReadOther);
            }
        }
    }
}

} // namespace

int main(int argc, char *argv[])
{
    LocaleService::applyFromConfigEarly();

    // Wayland app_id ↔ StartupWMClass=webappstation (Gear Lever / .desktop).
    // Deve ser chamado antes do QApplication (exigência do Qt Wayland).
    QGuiApplication::setDesktopFileName(QStringLiteral("webappstation"));

    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("webappstation"));
    QCoreApplication::setApplicationVersion(
        QStringLiteral(WEBAPPSTATION_VERSION));
    QCoreApplication::setOrganizationName(QStringLiteral("webappstation"));
    QGuiApplication::setApplicationDisplayName(QCoreApplication::translate(
        "WebAppStation", "Estação de Aplicativos Web"));

    LocaleService::finishI18nSetup();
    prependAppDirIconThemePath();
    ensureUserHicolorAppIcon();

    // Estilo único DE-agnóstico (Qt 6 puro, sem dependências KDE/Plasma).
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    const QIcon appIcon = applicationIcon();
    QApplication::setWindowIcon(appIcon);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider());
    auto *controller = new AppController(&app);
    // Paleta Fusion dark/light antes do QML (portal / preferência).
    controller->themeService()->apply();
    engine.rootContext()->setContextProperty(QStringLiteral("App"), controller);

    engine.loadFromModule(QStringLiteral("WebAppStation"),
                          QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }
    for (QObject *obj : engine.rootObjects()) {
        if (auto *win = qobject_cast<QQuickWindow *>(obj)) {
            win->setIcon(appIcon);
        }
    }

    return app.exec();
}
