// SPDX-License-Identifier: MIT
#include <QCoreApplication>
#include <QTest>

#include "LocaleService.h"

#include "common/TempHome.h"

namespace {

QString trUi(const char *text)
{
    return QCoreApplication::translate("WebAppStation", text);
}

} // namespace

class TstLocale : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_home.isValid());
        LocaleService::finishI18nSetup();
    }

    void english_translates_core_ui_strings()
    {
        LocaleService locale;
        locale.setLanguage(QStringLiteral("en"));
        LocaleService::finishI18nSetup();
        QCOMPARE(trUi("Adicionar"), QStringLiteral("Add"));
        QCOMPARE(trUi("Editar"), QStringLiteral("Edit"));
        QCOMPARE(trUi("Remover"), QStringLiteral("Remove"));
        QCOMPARE(trUi("Abrir"), QStringLiteral("Launch"));
        QCOMPARE(trUi("Aplicativos Web"), QStringLiteral("Web Apps"));
        QCOMPARE(trUi("Estação de Aplicativos Web"),
                 QStringLiteral("Web App Station"));
        QCOMPARE(trUi("Adicionar aplicativo web"),
                 QStringLiteral("Add a new web app"));
        QCOMPARE(trUi("Idioma"), QStringLiteral("Language"));
        QCOMPARE(trUi("Aparência"), QStringLiteral("Appearance"));
        QCOMPARE(trUi("Claro"), QStringLiteral("Light"));
        QCOMPARE(trUi("Escuro"), QStringLiteral("Dark"));
        QCOMPARE(trUi("Atualizações"), QStringLiteral("Updates"));
        QCOMPARE(trUi("Sair"), QStringLiteral("Quit"));
        QCOMPARE(trUi("Escolher arquivo..."), QStringLiteral("Choose file..."));
    }

    void portuguese_keeps_source_msgids()
    {
        LocaleService locale;
        locale.setLanguage(QStringLiteral("pt_BR"));
        LocaleService::finishI18nSetup();
        QCOMPARE(trUi("Adicionar"), QStringLiteral("Adicionar"));
        QCOMPARE(trUi("Aplicativos Web"), QStringLiteral("Aplicativos Web"));
        QCOMPARE(trUi("Estação de Aplicativos Web"),
                 QStringLiteral("Estação de Aplicativos Web"));
        QCOMPARE(trUi("Adicionar aplicativo web"),
                 QStringLiteral("Adicionar aplicativo web"));
        QCOMPARE(trUi("Idioma"), QStringLiteral("Idioma"));
    }

    void locale_service_persists_and_applies_override()
    {
        LocaleService locale;
        locale.setLanguage(QStringLiteral("en"));
        QCOMPARE(locale.language(), QStringLiteral("en"));
        LocaleService::finishI18nSetup();
        QCOMPARE(trUi("Adicionar"), QStringLiteral("Add"));

        locale.setLanguage(QStringLiteral("pt_BR"));
        QCOMPARE(locale.language(), QStringLiteral("pt_BR"));
        LocaleService::finishI18nSetup();
        QCOMPARE(trUi("Adicionar"), QStringLiteral("Adicionar"));
    }

    void host_locale_survives_ui_override()
    {
        qputenv("LANG", "pt_BR.UTF-8");
        qputenv("LANGUAGE", "pt_BR");
        LocaleService::applyFromConfigEarly();
        QCOMPARE(LocaleService::hostLocaleBcp47(), QStringLiteral("pt_BR"));
        QVERIFY(LocaleService::hostLangEnv().startsWith(QStringLiteral("pt_BR")));

        // UI em inglês não deve apagar o locale capturado do host.
        LocaleService locale;
        locale.setLanguage(QStringLiteral("en"));
        LocaleService::finishI18nSetup();
        QCOMPARE(LocaleService::hostLocaleBcp47(), QStringLiteral("pt_BR"));
    }

private:
    TempHome m_home;
};

QTEST_GUILESS_MAIN(TstLocale)
#include "tst_locale.moc"
