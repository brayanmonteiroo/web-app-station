// SPDX-License-Identifier: MIT
#pragma once

#include <QString>

/** Leitura/escrita de chaves em webappstation/ui.conf (sem apagar outras). */
namespace UiConfig {

[[nodiscard]] QString configPath();
[[nodiscard]] QString readKey(const QString &key, const QString &fallback = {});
void writeKey(const QString &key, const QString &value);

} // namespace UiConfig
