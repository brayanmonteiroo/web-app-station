// SPDX-License-Identifier: MIT
#include "UiConfig.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

namespace UiConfig {

QString configPath()
{
    if (qEnvironmentVariableIsSet("WEBAPPSTATION_CONFIG_DIR")) {
        return QDir(qEnvironmentVariable("WEBAPPSTATION_CONFIG_DIR"))
            .filePath(QStringLiteral("ui.conf"));
    }
    return QDir(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation))
        .filePath(QStringLiteral("webappstation/ui.conf"));
}

QString readKey(const QString &key, const QString &fallback)
{
    QFile file(configPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return fallback;
    }
    const QString prefix = key + QLatin1Char('=');
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith(prefix)) {
            return line.mid(prefix.size()).trimmed();
        }
    }
    return fallback;
}

void writeKey(const QString &key, const QString &value)
{
    const QString path = configPath();
    QDir().mkpath(QFileInfo(path).absolutePath());

    QStringList lines;
    bool replaced = false;
    const QString prefix = key + QLatin1Char('=');
    {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            while (!in.atEnd()) {
                QString line = in.readLine();
                const QString trimmed = line.trimmed();
                if (trimmed.startsWith(prefix)) {
                    lines.append(prefix + value);
                    replaced = true;
                } else if (!trimmed.isEmpty()) {
                    lines.append(trimmed);
                }
            }
        }
    }
    if (!replaced) {
        lines.append(prefix + value);
    }

    QFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }
    QTextStream stream(&out);
    for (const QString &line : lines) {
        stream << line << '\n';
    }
}

} // namespace UiConfig
