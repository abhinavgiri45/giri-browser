#include "browser_store.hpp"
#include "browser_logic.hpp"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>

#include <algorithm>

BrowserStore::BrowserStore(const QString &databasePath)
{
    const QByteArray path = QFile::encodeName(databasePath);
    const int result = sqlite3_open_v2(path.constData(), &database_,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr);
    if (result != SQLITE_OK) {
        error_ = database_ != nullptr
            ? QString::fromUtf8(sqlite3_errmsg(database_))
            : QStringLiteral("Unable to allocate SQLite database handle");
        if (database_ != nullptr) {
            sqlite3_close(database_);
            database_ = nullptr;
        }
        return;
    }

    sqlite3_busy_timeout(database_, 3000);
    if (!execute("PRAGMA foreign_keys = ON;") ||
        !execute("PRAGMA journal_mode = WAL;") ||
        !execute("CREATE TABLE IF NOT EXISTS history ("
                 "id INTEGER PRIMARY KEY, title TEXT NOT NULL, "
                 "url TEXT NOT NULL, visited_at INTEGER NOT NULL);") ||
        !execute("CREATE INDEX IF NOT EXISTS history_visited_at "
                 "ON history(visited_at DESC);") ||
        !execute("CREATE TABLE IF NOT EXISTS bookmarks ("
                 "id INTEGER PRIMARY KEY, title TEXT NOT NULL, "
                 "url TEXT NOT NULL UNIQUE, created_at INTEGER NOT NULL);")) {
        error_ = QString::fromUtf8(sqlite3_errmsg(database_));
    }
}

BrowserStore::~BrowserStore()
{
    if (database_ != nullptr) {
        sqlite3_close(database_);
    }
}

bool BrowserStore::isOpen() const noexcept
{
    return database_ != nullptr && error_.isEmpty();
}

QString BrowserStore::errorString() const
{
    return error_;
}

bool BrowserStore::execute(const char *sql) const
{
    if (database_ == nullptr) {
        return false;
    }
    char *message = nullptr;
    const int result = sqlite3_exec(database_, sql, nullptr, nullptr, &message);
    if (message != nullptr) {
        sqlite3_free(message);
    }
    return result == SQLITE_OK;
}

bool BrowserStore::addHistory(const QString &title, const QUrl &url)
{
    if (!isOpen() || !url.isValid() || url.isEmpty() ||
        (url.scheme() != QStringLiteral("http") &&
         url.scheme() != QStringLiteral("https"))) {
        return false;
    }

    sqlite3_stmt *statement = nullptr;
    constexpr const char *sql =
        "INSERT INTO history(title, url, visited_at) VALUES(?1, ?2, ?3);";
    if (sqlite3_prepare_v2(database_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }

    const QByteArray titleBytes = title.toUtf8();
    const QByteArray urlBytes = historySafeUrl(url).toString(QUrl::FullyEncoded).toUtf8();
    sqlite3_bind_text(statement, 1, titleBytes.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 2, urlBytes.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(statement, 3, QDateTime::currentSecsSinceEpoch());
    const bool success = sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    return success;
}

bool BrowserStore::addBookmark(const QString &title, const QUrl &url)
{
    if (!isOpen() || !url.isValid() || url.isEmpty() ||
        (url.scheme() != QStringLiteral("http") &&
         url.scheme() != QStringLiteral("https"))) {
        return false;
    }

    sqlite3_stmt *statement = nullptr;
    constexpr const char *sql =
        "INSERT INTO bookmarks(title, url, created_at) VALUES(?1, ?2, ?3) "
        "ON CONFLICT(url) DO UPDATE SET title=excluded.title;";
    if (sqlite3_prepare_v2(database_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }

    const QByteArray titleBytes = title.toUtf8();
    const QByteArray urlBytes = url.toString(QUrl::FullyEncoded).toUtf8();
    sqlite3_bind_text(statement, 1, titleBytes.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 2, urlBytes.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(statement, 3, QDateTime::currentSecsSinceEpoch());
    const bool success = sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    return success;
}

bool BrowserStore::removeBookmark(const QUrl &url)
{
    if (!isOpen() || !url.isValid() || url.isEmpty()) {
        return false;
    }
    sqlite3_stmt *statement = nullptr;
    constexpr const char *sql = "DELETE FROM bookmarks WHERE url=?1;";
    if (sqlite3_prepare_v2(database_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    const QByteArray urlBytes = url.toString(QUrl::FullyEncoded).toUtf8();
    const bool bound = sqlite3_bind_text(statement, 1, urlBytes.constData(), -1,
                                         SQLITE_TRANSIENT) == SQLITE_OK;
    const bool success = bound && sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    return success;
}

bool BrowserStore::clearHistory()
{
    return isOpen() && execute("DELETE FROM history;");
}

QList<HistoryEntry> BrowserStore::history(int limit) const
{
    QList<HistoryEntry> entries;
    if (!isOpen()) {
        return entries;
    }

    sqlite3_stmt *statement = nullptr;
    constexpr const char *sql =
        "SELECT title, url, visited_at FROM history "
        "ORDER BY visited_at DESC LIMIT ?1;";
    if (sqlite3_prepare_v2(database_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        return entries;
    }
    sqlite3_bind_int(statement, 1, std::clamp(limit, 1, 5000));

    while (sqlite3_step(statement) == SQLITE_ROW) {
        const auto *title = reinterpret_cast<const char *>(sqlite3_column_text(statement, 0));
        const auto *url = reinterpret_cast<const char *>(sqlite3_column_text(statement, 1));
        entries.append({
            QString::fromUtf8(title != nullptr ? title : ""),
            QUrl(QString::fromUtf8(url != nullptr ? url : "")),
            sqlite3_column_int64(statement, 2)
        });
    }
    sqlite3_finalize(statement);
    return entries;
}

QList<BookmarkEntry> BrowserStore::bookmarks() const
{
    QList<BookmarkEntry> entries;
    if (!isOpen()) {
        return entries;
    }

    sqlite3_stmt *statement = nullptr;
    constexpr const char *sql =
        "SELECT title, url FROM bookmarks ORDER BY title COLLATE NOCASE;";
    if (sqlite3_prepare_v2(database_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        return entries;
    }

    while (sqlite3_step(statement) == SQLITE_ROW) {
        const auto *title = reinterpret_cast<const char *>(sqlite3_column_text(statement, 0));
        const auto *url = reinterpret_cast<const char *>(sqlite3_column_text(statement, 1));
        entries.append({
            QString::fromUtf8(title != nullptr ? title : ""),
            QUrl(QString::fromUtf8(url != nullptr ? url : ""))
        });
    }
    sqlite3_finalize(statement);
    return entries;
}
