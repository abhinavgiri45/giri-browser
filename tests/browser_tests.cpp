#include "../src/browser_logic.hpp"
#include "../src/browser_store.hpp"

#include <QTemporaryDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QUrlQuery>
#include <QtTest>

class BrowserTests final : public QObject {
    Q_OBJECT

private slots:
    void searchProviderUrls();
    void addressResolution();
    void sensitiveHistoryPartsAreRemoved();
    void bookmarkHistoryLifecycle();
    void databasePersistsAfterReopen();
    void sqliteOpenFailureReported();
    void downloadCollisionGetsUniqueName();
    void settingsPersist();
};

void BrowserTests::searchProviderUrls()
{
    const QUrl ddg = searchUrl(SearchProvider::DuckDuckGo, QStringLiteral("café 東京"));
    const QUrl google = searchUrl(SearchProvider::Google, QStringLiteral("café 東京"));
    QCOMPARE(ddg.host(), QStringLiteral("duckduckgo.com"));
    QCOMPARE(google.host(), QStringLiteral("www.google.com"));
    QCOMPARE(QUrlQuery(ddg).queryItemValue(QStringLiteral("q")), QStringLiteral("café 東京"));
    QCOMPARE(QUrlQuery(google).queryItemValue(QStringLiteral("q")), QStringLiteral("café 東京"));
}

void BrowserTests::addressResolution()
{
    const QUrl domain = resolveAddressInput(SearchProvider::DuckDuckGo,
                                             QStringLiteral("example.com/path"));
    QCOMPARE(domain.scheme(), QStringLiteral("https"));
    QCOMPARE(domain.host(), QStringLiteral("example.com"));

    const QUrl query = resolveAddressInput(SearchProvider::Google,
                                            QStringLiteral("two words"));
    QCOMPARE(query.host(), QStringLiteral("www.google.com"));
    QCOMPARE(QUrlQuery(query).queryItemValue(QStringLiteral("q")),
             QStringLiteral("two words"));

    QVERIFY(resolveAddressInput(SearchProvider::Google,
                                QStringLiteral("file:///etc/passwd")).isEmpty());
}

void BrowserTests::sensitiveHistoryPartsAreRemoved()
{
    const QUrl input(QStringLiteral(
        "https://alice:secret@example.com/path?keep=yes&access_token=hidden&CODE=private#fragment"));
    const QUrl safe = historySafeUrl(input);
    QVERIFY(safe.userInfo().isEmpty());
    QVERIFY(safe.fragment().isEmpty());
    QUrlQuery query(safe);
    QCOMPARE(query.queryItemValue(QStringLiteral("keep")), QStringLiteral("yes"));
    QVERIFY(!query.hasQueryItem(QStringLiteral("access_token")));
    QVERIFY(!query.hasQueryItem(QStringLiteral("CODE")));
    const QUrl searchHistory = historySafeUrl(searchUrl(SearchProvider::Google,
        QStringLiteral("private search phrase")));
    QVERIFY(!QUrlQuery(searchHistory).hasQueryItem(QStringLiteral("q")));
}

void BrowserTests::bookmarkHistoryLifecycle()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    BrowserStore store(directory.filePath(QStringLiteral("browser.sqlite")));
    QVERIFY2(store.isOpen(), qPrintable(store.errorString()));

    const QUrl page(QStringLiteral("https://example.com/?token=secret"));
    QVERIFY(store.addBookmark(QStringLiteral("Example"), page));
    QCOMPARE(store.bookmarks().size(), 1);
    QVERIFY(store.addHistory(QStringLiteral("Example"), page));
    QCOMPARE(store.history().size(), 1);
    QVERIFY(!store.history().first().url.query().contains(QStringLiteral("secret")));
    QVERIFY(store.removeBookmark(page));
    QVERIFY(store.bookmarks().isEmpty());
    QVERIFY(store.clearHistory());
    QVERIFY(store.history().isEmpty());

    QVERIFY(!store.addHistory(QStringLiteral("Local"), QUrl(QStringLiteral("file:///tmp/a"))));
    QVERIFY(!store.addBookmark(QStringLiteral("Local"), QUrl(QStringLiteral("file:///tmp/a"))));
}

void BrowserTests::sqliteOpenFailureReported()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    BrowserStore store(directory.path());
    QVERIFY(!store.isOpen());
    QVERIFY(!store.errorString().isEmpty());
}

void BrowserTests::databasePersistsAfterReopen()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("persistent.sqlite"));
    {
        BrowserStore store(path);
        QVERIFY(store.isOpen());
        QVERIFY(store.addBookmark(QStringLiteral("Persisted"),
            QUrl(QStringLiteral("https://example.org/"))));
        QVERIFY(store.addHistory(QStringLiteral("Persisted"),
            QUrl(QStringLiteral("https://example.org/"))));
    }
    {
        BrowserStore reopened(path);
        QVERIFY2(reopened.isOpen(), qPrintable(reopened.errorString()));
        QCOMPARE(reopened.bookmarks().size(), 1);
        QCOMPARE(reopened.history().size(), 1);
    }
}

void BrowserTests::downloadCollisionGetsUniqueName()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile existing(directory.filePath(QStringLiteral("report.pdf")));
    QVERIFY(existing.open(QIODevice::WriteOnly));
    existing.close();
    QCOMPARE(QFileInfo(collisionSafeDownloadPath(directory.path(), QStringLiteral("report.pdf")))
                 .fileName(), QStringLiteral("report (1).pdf"));
    QCOMPARE(QFileInfo(collisionSafeDownloadPath(directory.path(), QStringLiteral("../safe.txt")))
                 .fileName(), QStringLiteral("safe.txt"));
}

void BrowserTests::settingsPersist()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("settings.ini"));
    {
        QSettings settings(path, QSettings::IniFormat);
        settings.setValue(QStringLiteral("search/provider"), QStringLiteral("Google"));
        settings.sync();
        QCOMPARE(settings.status(), QSettings::NoError);
    }
    QSettings reopened(path, QSettings::IniFormat);
    QCOMPARE(reopened.value(QStringLiteral("search/provider")).toString(), QStringLiteral("Google"));
}

QTEST_GUILESS_MAIN(BrowserTests)
#include "browser_tests.moc"
