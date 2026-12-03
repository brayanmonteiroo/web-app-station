// SPDX-License-Identifier: MIT
#include "ThemeService.h"

#include "UiConfig.h"

#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>
#include <QtGlobal>

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusVariant>

namespace {

/** Paleta Fusion própria — AppImage não pode depender de GTK/Plasma do host. */
QPalette fusionPalette(bool dark)
{
    QPalette p;
    const QColor highlight(42, 130, 218);
    const QColor disabled(127, 127, 127);

    if (dark) {
        const QColor window(45, 45, 45);
        const QColor base(32, 32, 32);
        const QColor alt(53, 53, 53);
        const QColor text(240, 240, 240);
        const QColor button(60, 60, 60);

        p.setColor(QPalette::Window, window);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, alt);
        p.setColor(QPalette::ToolTipBase, QColor(25, 25, 25));
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::Button, button);
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::BrightText, Qt::red);
        p.setColor(QPalette::Link, highlight);
        p.setColor(QPalette::Highlight, highlight);
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::PlaceholderText, QColor(160, 160, 160));
        p.setColor(QPalette::Light, QColor(80, 80, 80));
        p.setColor(QPalette::Midlight, QColor(65, 65, 65));
        p.setColor(QPalette::Dark, QColor(30, 30, 30));
        p.setColor(QPalette::Mid, QColor(40, 40, 40));
        p.setColor(QPalette::Shadow, QColor(10, 10, 10));
    } else {
        // Claro “branco” com texto/ícone escuros (contraste).
        const QColor window(255, 255, 255);
        const QColor base(255, 255, 255);
        const QColor alt(245, 245, 245);
        const QColor text(26, 26, 26);
        const QColor button(240, 240, 240);

        p.setColor(QPalette::Window, window);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, alt);
        p.setColor(QPalette::ToolTipBase, QColor(255, 255, 220));
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::Button, button);
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::BrightText, Qt::red);
        p.setColor(QPalette::Link, highlight);
        p.setColor(QPalette::Highlight, highlight);
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::PlaceholderText, QColor(110, 110, 110));
        p.setColor(QPalette::Light, QColor(255, 255, 255));
        p.setColor(QPalette::Midlight, QColor(250, 250, 250));
        p.setColor(QPalette::Dark, QColor(160, 160, 160));
        p.setColor(QPalette::Mid, QColor(190, 190, 190));
        p.setColor(QPalette::Shadow, QColor(100, 100, 100));
    }

    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(80, 80, 80));
    p.setColor(QPalette::Disabled, QPalette::HighlightedText, disabled);
    return p;
}

uint unpackPortalColorScheme(const QVariant &raw)
{
    QVariant v = raw;
    if (v.canConvert<QDBusVariant>()) {
        v = v.value<QDBusVariant>().variant();
    }
    if (v.canConvert<QDBusVariant>()) {
        v = v.value<QDBusVariant>().variant();
    }
    bool ok = false;
    const uint u = v.toUInt(&ok);
    return ok ? u : 0u;
}

} // namespace

ThemeService::ThemeService(QObject *parent)
    : QObject(parent)
{
    connectPortal();
}

QString ThemeService::normalizeAppearance(const QString &raw)
{
    const QString code = raw.trimmed().toLower();
    if (code == QLatin1String("light") || code == QLatin1String("dark")
        || code == QLatin1String("system")) {
        return code;
    }
    return QStringLiteral("system");
}

QString ThemeService::appearance() const
{
    return normalizeAppearance(
        UiConfig::readKey(QStringLiteral("appearance"),
                          QStringLiteral("system")));
}

void ThemeService::setAppearance(const QString &code)
{
    const QString normalized = normalizeAppearance(code);
    const QString current = appearance();
    if (normalized != current) {
        UiConfig::writeKey(QStringLiteral("appearance"), normalized);
        Q_EMIT appearanceChanged();
    }
    apply();
}

bool ThemeService::portalPrefersDark(uint colorScheme)
{
    return colorScheme == 1u;
}

QColor ThemeService::windowColor() const
{
    return m_effectiveDark ? QColor(45, 45, 45) : QColor(255, 255, 255);
}

QColor ThemeService::baseColor() const
{
    return m_effectiveDark ? QColor(32, 32, 32) : QColor(255, 255, 255);
}

QColor ThemeService::textColor() const
{
    // Ícones simbólicos e labels usam isto — sempre contraste com windowColor.
    return m_effectiveDark ? QColor(240, 240, 240) : QColor(26, 26, 26);
}

QColor ThemeService::disabledTextColor() const
{
    return QColor(127, 127, 127);
}

QColor ThemeService::buttonColor() const
{
    return m_effectiveDark ? QColor(60, 60, 60) : QColor(240, 240, 240);
}

QColor ThemeService::highlightColor() const
{
    return QColor(42, 130, 218);
}

QColor ThemeService::highlightedTextColor() const
{
    return QColor(255, 255, 255);
}

QColor ThemeService::negativeColor() const
{
    // Claro: vermelho mais escuro; escuro: vermelho mais claro (contraste).
    return m_effectiveDark ? QColor(0xf4, 0x4f, 0x4f) : QColor(0xc0, 0x39, 0x2b);
}

QColor ThemeService::positiveColor() const
{
    return m_effectiveDark ? QColor(0x3d, 0xd4, 0x7c) : QColor(0x27, 0xae, 0x60);
}

QColor ThemeService::neutralColor() const
{
    return m_effectiveDark ? QColor(0xff, 0xb3, 0x4f) : QColor(0xf6, 0x74, 0x00);
}

bool ThemeService::resolveSystemDark() const
{
    QDBusInterface iface(
        QStringLiteral("org.freedesktop.portal.Desktop"),
        QStringLiteral("/org/freedesktop/portal/desktop"),
        QStringLiteral("org.freedesktop.portal.Settings"),
        QDBusConnection::sessionBus());
    if (iface.isValid()) {
        const QDBusMessage reply = iface.call(
            QStringLiteral("Read"),
            QStringLiteral("org.freedesktop.appearance"),
            QStringLiteral("color-scheme"));
        if (reply.type() == QDBusMessage::ReplyMessage
            && !reply.arguments().isEmpty()) {
            const uint scheme = unpackPortalColorScheme(reply.arguments().at(0));
            if (scheme == 1u || scheme == 2u) {
                return portalPrefersDark(scheme);
            }
        }
    }

    if (auto *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        if (app->styleHints()) {
            const auto scheme = app->styleHints()->colorScheme();
            if (scheme == Qt::ColorScheme::Dark) {
                return true;
            }
            if (scheme == Qt::ColorScheme::Light) {
                return false;
            }
        }
    }
    return false;
}

void ThemeService::applyPalette(bool dark)
{
    auto *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    if (!app) {
        return;
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (app->styleHints()) {
        app->styleHints()->setColorScheme(
            dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    }
#endif
    app->setPalette(fusionPalette(dark));
}

void ThemeService::apply()
{
    const QString pref = appearance();
    bool dark = false;
    if (pref == QLatin1String("dark")) {
        dark = true;
    } else if (pref == QLatin1String("light")) {
        dark = false;
    } else {
        dark = resolveSystemDark();
    }
    m_effectiveDark = dark;
    applyPalette(dark);
    // Sempre: QML (icon.color / Theme.*) precisa refrescar ao mudar Aparência.
    Q_EMIT effectiveChanged();
}

void ThemeService::connectPortal()
{
    if (m_portalConnected) {
        return;
    }
    m_portalConnected = QDBusConnection::sessionBus().connect(
        QStringLiteral("org.freedesktop.portal.Desktop"),
        QStringLiteral("/org/freedesktop/portal/desktop"),
        QStringLiteral("org.freedesktop.portal.Settings"),
        QStringLiteral("SettingChanged"),
        this,
        SLOT(onPortalSettingChanged(QString,QString,QDBusVariant)));
}

void ThemeService::onPortalSettingChanged(const QString &ns, const QString &key,
                                          const QDBusVariant &)
{
    if (ns == QLatin1String("org.freedesktop.appearance")
        && key == QLatin1String("color-scheme")
        && appearance() == QLatin1String("system")) {
        apply();
    }
}
