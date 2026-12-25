#include "browser_logic.hpp"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringList>
#include <QUrlQuery>

QString searchProviderName(SearchProvider provider)
{
    return provider == SearchProvider::Google
        ? QStringLiteral("Google") : QStringLiteral("DuckDuckGo");
}

QUrl searchUrl(SearchProvider provider, const QString &query)
{
    QUrl url(provider == SearchProvider::Google
        ? QStringLiteral("https://www.google.com/search")
        : QStringLiteral("https://duckduckgo.com/"));
    QUrlQuery parameters;
    parameters.addQueryItem(QStringLiteral("q"), query);
    url.setQuery(parameters);
    return url;
}

QUrl resolveAddressInput(SearchProvider provider, const QString &input)
{
    const QString value = input.trimmed();
    if (value.isEmpty()) {
        return {};
    }

    const QUrl parsed(value, QUrl::TolerantMode);
    if (value.contains(QStringLiteral("://"))) {
        if (!parsed.isValid() || parsed.host().isEmpty() ||
            (parsed.scheme() != QStringLiteral("https") &&
             parsed.scheme() != QStringLiteral("http"))) {
            return {};
        }
        return parsed;
    }

    const bool hasWhitespace = value.contains(QRegularExpression(QStringLiteral("\\s")));
    const bool looksLikeHost = !hasWhitespace &&
        (value.contains(QLatin1Char('.')) ||
         value.startsWith(QStringLiteral("localhost"), Qt::CaseInsensitive));
    if (looksLikeHost) {
        const QUrl address = QUrl::fromUserInput(value);
        if (address.isValid() && !address.host().isEmpty()) {
            QUrl secureAddress = address;
            secureAddress.setScheme(QStringLiteral("https"));
            if (secureAddress.scheme() == QStringLiteral("https") ||
                secureAddress.scheme() == QStringLiteral("http")) {
                return secureAddress;
            }
        }
        return {};
    }
    return searchUrl(provider, value);
}

QUrl historySafeUrl(const QUrl &url)
{
    QUrl safe = url;
    safe.setUserInfo(QString());
    safe.setFragment(QString());
    QUrlQuery query(safe);
    const QStringList sensitiveKeys = {
        QStringLiteral("token"), QStringLiteral("access_token"),
        QStringLiteral("refresh_token"), QStringLiteral("auth"),
        QStringLiteral("code"), QStringLiteral("password"),
        QStringLiteral("session"), QStringLiteral("sessionid"),
        QStringLiteral("api_key"), QStringLiteral("key")
    };
    const QString host = safe.host().toLower();
    QUrlQuery filtered;
    for (const auto &item : query.queryItems(QUrl::FullyDecoded)) {
        const QString normalizedKey = item.first.toLower();
        const bool searchQuery = normalizedKey == QStringLiteral("q") &&
            (host == QStringLiteral("duckduckgo.com") ||
             host.endsWith(QStringLiteral(".duckduckgo.com")) ||
             host == QStringLiteral("google.com") ||
             host.endsWith(QStringLiteral(".google.com")));
        if (!sensitiveKeys.contains(normalizedKey) && !searchQuery) {
            filtered.addQueryItem(item.first, item.second);
        }
    }
    safe.setQuery(filtered);
    return safe;
}

QString collisionSafeDownloadPath(const QString &directory, const QString &suggestedName)
{
    const QString filename = QFileInfo(suggestedName).fileName();
    const QString safeName = filename.isEmpty() || filename == QStringLiteral(".") ||
        filename == QStringLiteral("..") ? QStringLiteral("download") : filename;
    const QFileInfo original(safeName);
    const QString stem = original.completeBaseName().isEmpty()
        ? QStringLiteral("download") : original.completeBaseName();
    const QString suffix = original.suffix();
    const QDir targetDirectory(directory);
    QString candidate = targetDirectory.filePath(safeName);
    int number = 1;
    while (QFileInfo::exists(candidate)) {
        const QString numberedName = suffix.isEmpty()
            ? QStringLiteral("%1 (%2)").arg(stem).arg(number)
            : QStringLiteral("%1 (%2).%3").arg(stem).arg(number).arg(suffix);
        candidate = targetDirectory.filePath(numberedName);
        ++number;
    }
    return candidate;
}
