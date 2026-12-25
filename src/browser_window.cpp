#include "browser_window.hpp"

#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QStatusBar>
#include <QStringList>
#include <QFileInfo>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <QWebEngineDownloadRequest>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineView>
#include <QWidget>
#include <functional>

namespace {
QString dataPath(const QString &name)
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(base);
    return base + QLatin1Char('/') + name;
}

bool looksLikeAddress(const QString &text)
{
    if (text.contains(QRegularExpression(QStringLiteral("\\s")))) {
        return false;
    }
    const QUrl candidate = QUrl::fromUserInput(text);
    return candidate.isValid() && !candidate.host().isEmpty() &&
        (text.contains(QLatin1Char('.')) || text.startsWith(QStringLiteral("localhost")) ||
         text.startsWith(QStringLiteral("http://")) ||
         text.startsWith(QStringLiteral("https://")));
}
}

BrowserWindow::BrowserWindow(QWidget *parent)
    : QMainWindow(parent),
      store_(dataPath(QStringLiteral("browser.sqlite")))
{
    setWindowTitle(QStringLiteral("Giri Browser"));
    resize(1280, 820);

    profile_ = new QWebEngineProfile(QStringLiteral("GiriDefault"), this);
    profile_->setPersistentStoragePath(dataPath(QStringLiteral("webengine")));
    profile_->setCachePath(dataPath(QStringLiteral("cache")));
    profile_->setPersistentCookiesPolicy(QWebEngineProfile::ForcePersistentCookies);
    connect(profile_, &QWebEngineProfile::downloadRequested,
            this, &BrowserWindow::handleDownload);

    auto *toolbar = addToolBar(QStringLiteral("Navigation"));
    toolbar->setMovable(false);
    toolbar->setFloatable(false);

    auto addButton = [toolbar](const QString &label, const QString &tooltip,
                               const std::function<void()> &callback) {
        auto *button = new QToolButton(toolbar);
        button->setText(label);
        button->setToolTip(tooltip);
        button->setAutoRaise(true);
        toolbar->addWidget(button);
        QObject::connect(button, &QToolButton::clicked, callback);
        return button;
    };

    addButton(QStringLiteral("←"), QStringLiteral("Back"), [this] {
        if (currentView()) currentView()->back();
    });
    addButton(QStringLiteral("→"), QStringLiteral("Forward"), [this] {
        if (currentView()) currentView()->forward();
    });
    addButton(QStringLiteral("↻"), QStringLiteral("Reload"), [this] {
        if (currentView()) currentView()->reload();
    });
    addButton(QStringLiteral("⌂"), QStringLiteral("Home"), [this] {
        navigate(selectedSearchEngine() == QStringLiteral("Google")
            ? QStringLiteral("https://www.google.com/")
            : QStringLiteral("https://duckduckgo.com/"));
    });

    searchEngine_ = new QComboBox(toolbar);
    searchEngine_->addItem(QStringLiteral("DuckDuckGo"), QStringLiteral("DuckDuckGo"));
    searchEngine_->addItem(QStringLiteral("Google"), QStringLiteral("Google"));
    toolbar->addWidget(searchEngine_);

    addressBar_ = new QLineEdit(toolbar);
    addressBar_->setPlaceholderText(
        QStringLiteral("Search with DuckDuckGo or enter a website address"));
    addressBar_->setClearButtonEnabled(true);
    addressBar_->setMinimumWidth(360);
    toolbar->addWidget(addressBar_);
    connect(addressBar_, &QLineEdit::returnPressed,
            this, &BrowserWindow::navigateFromAddressBar);

    addButton(QStringLiteral("+"), QStringLiteral("New tab"), [this] {
        createTab();
    });
    addButton(QStringLiteral("★"), QStringLiteral("Bookmark this page"), [this] {
        addBookmark();
    });

    auto *historyMenu = menuBar()->addMenu(QStringLiteral("History"));
    QAction *showHistoryAction = historyMenu->addAction(QStringLiteral("Show history"));
    connect(showHistoryAction, &QAction::triggered, this, &BrowserWindow::showHistory);

    auto *bookmarksMenu = menuBar()->addMenu(QStringLiteral("Bookmarks"));
    QAction *showBookmarksAction = bookmarksMenu->addAction(QStringLiteral("Show bookmarks"));
    connect(showBookmarksAction, &QAction::triggered, this, &BrowserWindow::showBookmarks);

    tabs_ = new QTabWidget(this);
    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    setCentralWidget(tabs_);
    connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) {
        if (tabs_->count() == 1) {
            createTab();
        }
        QWidget *page = tabs_->widget(index);
        tabs_->removeTab(index);
        page->deleteLater();
    });
    connect(tabs_, &QTabWidget::currentChanged,
            this, [this](int) { updateWindowTitle(); });

    createTab(QUrl(QStringLiteral("https://duckduckgo.com/")));
}

QWebEngineView *BrowserWindow::currentView() const
{
    return qobject_cast<QWebEngineView *>(tabs_->currentWidget());
}

void BrowserWindow::createTab(const QUrl &url)
{
    auto *view = new QWebEngineView(tabs_);
    view->setPage(new QWebEnginePage(profile_, view));
    const int index = tabs_->addTab(view, QStringLiteral("New Tab"));
    tabs_->setCurrentIndex(index);

    connect(view, &QWebEngineView::titleChanged, this, [this, view](const QString &title) {
        const int tabIndex = tabs_->indexOf(view);
        if (tabIndex >= 0) {
            tabs_->setTabText(tabIndex, title.isEmpty()
                ? QStringLiteral("New Tab") : title.left(32));
            tabs_->setTabToolTip(tabIndex, title);
        }
        updateWindowTitle();
    });
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) {
            updateAddressBar(changedUrl);
        }
    });
    connect(view, &QWebEngineView::loadFinished, this, [this, view](bool ok) {
        if (ok && view->url().scheme() != QStringLiteral("about")) {
            store_.addHistory(view->title(), view->url());
        }
    });
    view->load(url);
    addressBar_->setFocus();
}

void BrowserWindow::navigateFromAddressBar()
{
    navigate(addressBar_->text().trimmed());
}

void BrowserWindow::navigate(const QString &input)
{
    if (input.trimmed().isEmpty() || currentView() == nullptr) {
        return;
    }
    const QString value = input.trimmed();
    if (looksLikeAddress(value)) {
        QUrl url = QUrl::fromUserInput(value);
        if (url.scheme().isEmpty()) {
            url.setScheme(QStringLiteral("https"));
        }
        currentView()->load(url);
        return;
    }
    currentView()->load(searchUrl(value));
}

QUrl BrowserWindow::searchUrl(const QString &query) const
{
    const QString base = selectedSearchEngine() == QStringLiteral("Google")
        ? QStringLiteral("https://www.google.com/search")
        : QStringLiteral("https://duckduckgo.com/");
    QUrl url(base);
    QUrlQuery parameters;
    parameters.addQueryItem(QStringLiteral("q"), query);
    url.setQuery(parameters);
    return url;
}

QString BrowserWindow::selectedSearchEngine() const
{
    return searchEngine_->currentData().toString();
}

void BrowserWindow::updateAddressBar(const QUrl &url)
{
    addressBar_->setText(url.toString(QUrl::FullyEncoded));
    addressBar_->setCursorPosition(0);
}

void BrowserWindow::updateWindowTitle()
{
    const QString title = currentView() != nullptr && !currentView()->title().isEmpty()
        ? currentView()->title() : QStringLiteral("New Tab");
    setWindowTitle(title + QStringLiteral(" — Giri Browser"));
}

void BrowserWindow::addBookmark()
{
    if (currentView() == nullptr || currentView()->url().isEmpty()) {
        return;
    }
    if (!store_.addBookmark(currentView()->title(), currentView()->url())) {
        QMessageBox::warning(this, QStringLiteral("Bookmark"),
            QStringLiteral("Could not save this bookmark to the browser database."));
        return;
    }
    statusBar()->showMessage(QStringLiteral("Bookmark saved"), 2500);
}

void BrowserWindow::showHistory()
{
    QStringList lines;
    for (const HistoryEntry &entry : store_.history()) {
        lines.append(entry.title + QStringLiteral("\n") + entry.url.toString());
    }
    QMessageBox dialog(this);
    dialog.setWindowTitle(QStringLiteral("Browsing history"));
    dialog.setText(lines.isEmpty()
        ? QStringLiteral("No browsing history yet.")
        : lines.mid(0, 40).join(QStringLiteral("\n\n")));
    dialog.setStandardButtons(QMessageBox::Ok);
    dialog.exec();
}

void BrowserWindow::showBookmarks()
{
    const QList<BookmarkEntry> entries = store_.bookmarks();
    if (entries.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Bookmarks"),
                                 QStringLiteral("No bookmarks saved yet."));
        return;
    }
    QStringList lines;
    for (const BookmarkEntry &entry : entries) {
        lines.append(entry.title + QStringLiteral("\n") + entry.url.toString());
    }
    QMessageBox::information(this, QStringLiteral("Bookmarks"),
                             lines.join(QStringLiteral("\n\n")));
}

void BrowserWindow::handleDownload(QWebEngineDownloadRequest *download)
{
    if (download == nullptr) {
        return;
    }
    const QString suggested = download->downloadFileName();
    const QString destination = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save download"),
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)
            + QLatin1Char('/') + suggested);
    if (destination.isEmpty()) {
        download->cancel();
        return;
    }
    const QFileInfo fileInfo(destination);
    download->setDownloadDirectory(fileInfo.absolutePath());
    download->setDownloadFileName(fileInfo.fileName());
    download->accept();
    statusBar()->showMessage(QStringLiteral("Download started: ") + fileInfo.fileName(),
                             5000);
}
