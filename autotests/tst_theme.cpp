// SPDX-License-Identifier: MIT
#include <QGuiApplication>
#include <QPalette>
#include <QTest>

#include "ThemeService.h"
#include "UiConfig.h"

#include "common/TempHome.h"

class TstTheme : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_home.isValid());
    }

    void normalize_appearance()
    {
        QCOMPARE(ThemeService::normalizeAppearance(QStringLiteral("system")),
                 QStringLiteral("system"));
        QCOMPARE(ThemeService::normalizeAppearance(QStringLiteral("LIGHT")),
                 QStringLiteral("light"));
        QCOMPARE(ThemeService::normalizeAppearance(QStringLiteral("Dark")),
                 QStringLiteral("dark"));
        QCOMPARE(ThemeService::normalizeAppearance(QStringLiteral("nope")),
                 QStringLiteral("system"));
    }

    void portal_prefers_dark_mapping()
    {
        QVERIFY(!ThemeService::portalPrefersDark(0));
        QVERIFY(ThemeService::portalPrefersDark(1));
        QVERIFY(!ThemeService::portalPrefersDark(2));
    }

    void appearance_persists_in_uiconf()
    {
        ThemeService theme;
        QCOMPARE(theme.appearance(), QStringLiteral("system"));

        theme.setAppearance(QStringLiteral("dark"));
        QCOMPARE(theme.appearance(), QStringLiteral("dark"));
        QCOMPARE(UiConfig::readKey(QStringLiteral("appearance")),
                 QStringLiteral("dark"));
        QVERIFY(theme.isDark());

        theme.setAppearance(QStringLiteral("light"));
        QCOMPARE(theme.appearance(), QStringLiteral("light"));
        QVERIFY(!theme.isDark());

        theme.setAppearance(QStringLiteral("system"));
        QCOMPARE(theme.appearance(), QStringLiteral("system"));
    }

    void language_and_appearance_share_uiconf()
    {
        UiConfig::writeKey(QStringLiteral("language"), QStringLiteral("en"));
        UiConfig::writeKey(QStringLiteral("appearance"),
                           QStringLiteral("dark"));
        QCOMPARE(UiConfig::readKey(QStringLiteral("language")),
                 QStringLiteral("en"));
        QCOMPARE(UiConfig::readKey(QStringLiteral("appearance")),
                 QStringLiteral("dark"));

        UiConfig::writeKey(QStringLiteral("language"), QStringLiteral("pt_BR"));
        QCOMPARE(UiConfig::readKey(QStringLiteral("appearance")),
                 QStringLiteral("dark"));
        QCOMPARE(UiConfig::readKey(QStringLiteral("language")),
                 QStringLiteral("pt_BR"));
    }

    void apply_palette_offscreen_does_not_crash()
    {
        ThemeService theme;
        theme.setAppearance(QStringLiteral("dark"));
        theme.apply();
        QVERIFY(theme.isDark());
        const QColor windowText =
            qApp->palette().color(QPalette::WindowText);
        QVERIFY(windowText.lightness() > 128);

        theme.setAppearance(QStringLiteral("light"));
        theme.apply();
        QVERIFY(!theme.isDark());
    }

private:
    TempHome m_home;
};

QTEST_MAIN(TstTheme)
#include "tst_theme.moc"
