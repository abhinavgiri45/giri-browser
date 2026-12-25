#pragma once

#include <QString>
#include <QUrl>

enum class SearchProvider { DuckDuckGo, Google };

[[nodiscard]] QString searchProviderName(SearchProvider provider);
[[nodiscard]] QUrl searchUrl(SearchProvider provider, const QString &query);
[[nodiscard]] QUrl resolveAddressInput(SearchProvider provider, const QString &input);
[[nodiscard]] QUrl historySafeUrl(const QUrl &url);
[[nodiscard]] QString collisionSafeDownloadPath(const QString &directory,
                                                const QString &suggestedName);
