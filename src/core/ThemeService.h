// SPDX-License-Identifier: MIT
#pragma once

#include <QDBusVariant>
#include <QColor>
#include <QObject>
#include <QString>

class ThemeService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appearance READ appearance WRITE setAppearance NOTIFY
                   appearanceChanged)
    /** true se a aparência efectiva (após resolver system) é escura. */
    Q_PROPERTY(bool dark READ isDark NOTIFY effectiveChanged)
    /** Cores da paleta Fusion imposta (não herda GTK/Plasma do host). */
    Q_PROPERTY(QColor windowColor READ windowColor NOTIFY effectiveChanged)
    Q_PROPERTY(QColor baseColor READ baseColor NOTIFY effectiveChanged)
    Q_PROPERTY(QColor textColor READ textColor NOTIFY effectiveChanged)
    Q_PROPERTY(QColor disabledTextColor READ disabledTextColor NOTIFY
                   effectiveChanged)
    Q_PROPERTY(QColor buttonColor READ buttonColor NOTIFY effectiveChanged)
    Q_PROPERTY(QColor highlightColor READ highlightColor NOTIFY effectiveChanged)
    Q_PROPERTY(QColor highlightedTextColor READ highlightedTextColor NOTIFY
                   effectiveChanged)
    /** Vermelho semântico (ex.: Remover) — contraste no claro e no escuro. */
    Q_PROPERTY(QColor negativeColor READ negativeColor NOTIFY effectiveChanged)
    Q_PROPERTY(QColor positiveColor READ positiveColor NOTIFY effectiveChanged)
    Q_PROPERTY(QColor neutralColor READ neutralColor NOTIFY effectiveChanged)

public:
    explicit ThemeService(QObject *parent = nullptr);

    /** system | light | dark — default system. */
    [[nodiscard]] QString appearance() const;
    Q_INVOKABLE void setAppearance(const QString &code);

    [[nodiscard]] bool isDark() const { return m_effectiveDark; }

    [[nodiscard]] QColor windowColor() const;
    [[nodiscard]] QColor baseColor() const;
    [[nodiscard]] QColor textColor() const;
    [[nodiscard]] QColor disabledTextColor() const;
    [[nodiscard]] QColor buttonColor() const;
    [[nodiscard]] QColor highlightColor() const;
    [[nodiscard]] QColor highlightedTextColor() const;
    [[nodiscard]] QColor negativeColor() const;
    [[nodiscard]] QColor positiveColor() const;
    [[nodiscard]] QColor neutralColor() const;

    /** Aplica paleta Fusion conforme preferência + portal/sistema. */
    Q_INVOKABLE void apply();

    /** Mapeia uint do portal (0/1/2) → prefer dark? */
    [[nodiscard]] static bool portalPrefersDark(uint colorScheme);

    [[nodiscard]] static QString normalizeAppearance(const QString &raw);

Q_SIGNALS:
    void appearanceChanged();
    void effectiveChanged();

private Q_SLOTS:
    void onPortalSettingChanged(const QString &ns, const QString &key,
                                const QDBusVariant &value);

private:
    void connectPortal();
    [[nodiscard]] bool resolveSystemDark() const;
    void applyPalette(bool dark);

    bool m_effectiveDark = false;
    bool m_portalConnected = false;
};
