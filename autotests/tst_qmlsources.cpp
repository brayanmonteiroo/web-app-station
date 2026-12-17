// SPDX-License-Identifier: MIT
#include <QFile>
#include <QTest>

class TstQmlSources : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void qml_is_pure_qt6_without_kirigami()
    {
        const QStringList files = {
            QStringLiteral(SOURCE_DIR "/src/qml/Main.qml"),
            QStringLiteral(SOURCE_DIR "/src/qml/AppMenuTitle.qml"),
            QStringLiteral(SOURCE_DIR "/src/qml/pages/WebAppListPage.qml"),
            QStringLiteral(SOURCE_DIR "/src/qml/pages/WebAppEditorPage.qml"),
            QStringLiteral(SOURCE_DIR "/src/qml/pages/FaviconPage.qml"),
            QStringLiteral(SOURCE_DIR "/src/qml/pages/AboutPage.qml"),
            QStringLiteral(SOURCE_DIR "/src/qml/pages/ShortcutsPage.qml"),
        };
        for (const QString &path : files) {
            QFile f(path);
            QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text),
                     qPrintable(path));
            const QString content = QString::fromUtf8(f.readAll());
            QVERIFY2(!content.contains(QStringLiteral("org.kde.kirigami")),
                     qPrintable(path));
            QVERIFY2(!content.contains(QStringLiteral("i18n(")),
                     qPrintable(path));
        }
    }

    void list_page_is_portuguese()
    {
        QFile f(QStringLiteral(SOURCE_DIR "/src/qml/pages/WebAppListPage.qml"));
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString content = QString::fromUtf8(f.readAll());
        QVERIFY(content.contains(QStringLiteral("\"Adicionar\"")));
        QVERIFY(content.contains(QStringLiteral("\"Editar\"")));
        QVERIFY(content.contains(QStringLiteral("\"Remover\"")));
        QVERIFY(content.contains(QStringLiteral("\"Abrir\"")));
    }

    void about_and_shortcuts_are_portuguese()
    {
        QFile about(QStringLiteral(SOURCE_DIR "/src/qml/pages/AboutPage.qml"));
        QVERIFY(about.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString aboutText = QString::fromUtf8(about.readAll());
        QVERIFY(aboutText.contains(QStringLiteral("\"Sobre\"")));
        QVERIFY(aboutText.contains(
            QStringLiteral("\"Execute sites como se fossem aplicativos\"")));

        QFile shortcuts(
            QStringLiteral(SOURCE_DIR "/src/qml/pages/ShortcutsPage.qml"));
        QVERIFY(shortcuts.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString shortcutsText = QString::fromUtf8(shortcuts.readAll());
        QVERIFY(shortcutsText.contains(QStringLiteral("\"Atalhos de teclado\"")));
    }

    void editor_uses_param_utils_and_editable_browser_and_local_icon()
    {
        QFile f(QStringLiteral(SOURCE_DIR "/src/qml/pages/WebAppEditorPage.qml"));
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString content = QString::fromUtf8(f.readAll());
        QVERIFY(content.contains(QStringLiteral("ParamUtils")));
        QVERIFY(content.contains(QStringLiteral("--start-maximized")));
        QVERIFY(!content.contains(QStringLiteral("!editMode && App.browsers.length > 1")));
        QVERIFY(content.contains(QStringLiteral("App.browsers.length > 0")));
        QVERIFY(content.contains(QStringLiteral("App.pickIconFile()")));
    }

    void main_has_appearance_menu_and_ctrl_w()
    {
        QFile f(QStringLiteral(SOURCE_DIR "/src/qml/Main.qml"));
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString content = QString::fromUtf8(f.readAll());
        QVERIFY(content.contains(QStringLiteral("\"Aparência\"")));
        QVERIFY(content.contains(QStringLiteral("themeService.setAppearance")));
        QVERIFY(content.contains(QStringLiteral("\"Claro\"")));
        QVERIFY(content.contains(QStringLiteral("\"Escuro\"")));
        QVERIFY(content.contains(QStringLiteral("openAppMenu")));
        QVERIFY(content.contains(QStringLiteral("\"Ctrl+W\"")));
    }

    void desktop_has_startup_wmclass()
    {
        QFile f(QStringLiteral(SOURCE_DIR "/org.kde.webappstation.desktop"));
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString content = QString::fromUtf8(f.readAll());
        QVERIFY(content.contains(QStringLiteral("StartupWMClass=webappstation")));

        // Wayland app_id deve resolver o .desktop real (Gear Lever / Plasma) e setIcon antes de show().
        QFile mainCpp(QStringLiteral(SOURCE_DIR "/src/main.cpp"));
        QVERIFY(mainCpp.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString mainText = QString::fromUtf8(mainCpp.readAll());
        QVERIFY(mainText.contains(QStringLiteral("resolveDesktopFileName()")));
        QVERIFY(mainText.contains(QStringLiteral("win->setIcon(appIcon)")));
        QVERIFY(mainText.contains(QStringLiteral("win->show()")));
    }
};

QTEST_GUILESS_MAIN(TstQmlSources)
#include "tst_qmlsources.moc"
