// SPDX-License-Identifier: MIT
#pragma once

#include <QDBusVariant>
#include <QObject>
#include <QString>

class ThemeService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appearance READ appearance WRITE setAppearance NOTIFY
                   appearanceChanged)
    /** true se a aparência efectiva (após resolver system) é escura. */
    Q_PROPERTY(bool dark READ isDark NOTIFY effectiveChanged)

public:
    explicit ThemeService(QObject *parent = nullptr);

    /** system | light | dark — default system. */
    [[nodiscard]] QString appearance() const;
    Q_INVOKABLE void setAppearance(const QString &code);

    [[nodiscard]] bool isDark() const { return m_effectiveDark; }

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
