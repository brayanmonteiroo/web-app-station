// SPDX-License-Identifier: MIT
#pragma once

#include <QObject>
#include <QString>

class LocaleService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)

public:
    explicit LocaleService(QObject *parent = nullptr);

    /** Preferência via LANG/LANGUAGE antes do QApplication. */
    static void applyFromConfigEarly();

    /**
     * Registra catálogos (.mo) e aplica override de idioma no KI18n.
     * Chamar depois de setApplicationDomain().
     */
    static void finishI18nSetup();

    /**
     * Locale do host capturado antes do override da UI (LANG original).
     * Usado pelos Web Apps (Firefox) para não herdar o idioma da Estação.
     * Ex.: "pt_BR.UTF-8" ou vazio.
     */
    [[nodiscard]] static QString hostLangEnv();
    /** LANGUAGE original da sessão (pode ser vazio). */
    [[nodiscard]] static QString hostLanguageEnv();
    /**
     * Tag BCP47 sem encoding (pt_BR → pt-BR). Vazio se LANG for C/POSIX/ausente.
     */
    [[nodiscard]] static QString hostLocaleBcp47();

    [[nodiscard]] QString language() const;
    Q_INVOKABLE void setLanguage(const QString &code);
    Q_INVOKABLE void restartApp();

Q_SIGNALS:
    void languageChanged();
    void restartRequired();
    void restartFailed(const QString &error);

private:
    [[nodiscard]] static QString configPath();
    [[nodiscard]] static QString loadLanguageCode();
    static void saveLanguageCode(const QString &code);
    static void applyLanguageEnv(const QString &code);
    static void registerLocaleDirs();
    static void applyLanguageOverride(const QString &code);
};
