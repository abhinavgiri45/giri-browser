#pragma once

#include <QList>
#include <QString>
#include <QUrl>

#include <sqlite3.h>

struct HistoryEntry {
    QString title;
    QUrl url;
    qint64 visitedAt = 0;
};

struct BookmarkEntry {
    QString title;
    QUrl url;
};

class BrowserStore final {
public:
    explicit BrowserStore(const QString &databasePath);
    ~BrowserStore();

    BrowserStore(const BrowserStore &) = delete;
    BrowserStore &operator=(const BrowserStore &) = delete;

    [[nodiscard]] bool isOpen() const noexcept;
    [[nodiscard]] QString errorString() const;
    bool addHistory(const QString &title, const QUrl &url);
    bool addBookmark(const QString &title, const QUrl &url);
    bool removeBookmark(const QUrl &url);
    bool clearHistory();
    [[nodiscard]] QList<HistoryEntry> history(int limit = 500) const;
    [[nodiscard]] QList<BookmarkEntry> bookmarks() const;

private:
    bool execute(const char *sql) const;
    sqlite3 *database_ = nullptr;
    QString error_;
};
