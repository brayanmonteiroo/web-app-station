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

QPalette darkFusionPalette()
{
    QPalette p;
    const QColor window(45, 45, 45);
    const QColor base(32, 32, 32);
    const QColor alt(53, 53, 53);
    const QColor text(240, 240, 240);
    const QColor disabled(127, 127, 127);
    const QColor highlight(42, 130, 218);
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
    // Read() devolve QDBusVariant aninhado.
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
    // Freedesktop: 0 = no preference, 1 = prefer dark, 2 = prefer light
    return colorScheme == 1u;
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
    if (dark) {
        app->setPalette(darkFusionPalette());
    } else {
        app->setPalette(QPalette());
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (app->styleHints()) {
        app->styleHints()->setColorScheme(
            dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    }
#endif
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
    const bool changed = (m_effectiveDark != dark);
    m_effectiveDark = dark;
    applyPalette(dark);
    if (changed) {
        Q_EMIT effectiveChanged();
    }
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
