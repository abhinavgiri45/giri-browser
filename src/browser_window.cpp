#include "browser_window.hpp"
#include "browser_logic.hpp"

#include <QAction>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeySequence>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QSettings>
#include <QStatusBar>
#include <QStringList>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QUrlQuery>
#include <QWebEngineDownloadRequest>
#include <QWebEngineCookieStore>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineView>
#include <QWidget>
#include <functional>

namespace {
class SafeWebPage final : public QWebEnginePage {
public:
    explicit SafeWebPage(QWebEngineProfile *profile, QObject *parent = nullptr)
        : QWebEnginePage(profile, parent)
    {
    }

protected:
    bool acceptNavigationRequest(const QUrl &url, NavigationType, bool) override
    {
        const QString scheme = url.scheme().toLower();
        return scheme == QStringLiteral("http") || scheme == QStringLiteral("https") ||
            (scheme == QStringLiteral("about") && url.toString() == QStringLiteral("about:blank"));
    }
};

QString dataPath(const QString &name)
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(base);
    return base + QLatin1Char('/') + name;
}

SearchProvider providerFromName(const QString &name)
{
    return name == QStringLiteral("Google")
        ? SearchProvider::Google : SearchProvider::DuckDuckGo;
}

QString permissionName(QWebEnginePage::Feature feature)
{
    switch (feature) {
    case QWebEnginePage::Geolocation: return QStringLiteral("location");
    case QWebEnginePage::MediaAudioCapture: return QStringLiteral("microphone");
    case QWebEnginePage::MediaVideoCapture: return QStringLiteral("camera");
    case QWebEnginePage::MediaAudioVideoCapture: return QStringLiteral("camera and microphone");
    case QWebEnginePage::Notifications: return QStringLiteral("notifications");
    case QWebEnginePage::DesktopVideoCapture: return QStringLiteral("screen capture");
    case QWebEnginePage::DesktopAudioVideoCapture: return QStringLiteral("screen and audio capture");
    case QWebEnginePage::MouseLock: return QStringLiteral("mouse lock");
    }
    return QStringLiteral("a browser feature");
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
    profile_->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, false);
    profile_->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, false);
    profile_->settings()->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, false);
    profile_->settings()->setAttribute(QWebEngineSettings::JavascriptCanAccessClipboard, false);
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
        navigate(settings_.value(QStringLiteral("browser/homepage"),
            QStringLiteral("https://duckduckgo.com/")).toString());
    });

    addButton(QStringLiteral("■"), QStringLiteral("Stop loading"), [this] {
        if (currentView() != nullptr) currentView()->stop();
    });

    searchEngine_ = new QComboBox(toolbar);
    searchEngine_->addItem(QStringLiteral("DuckDuckGo"), QStringLiteral("DuckDuckGo"));
    searchEngine_->addItem(QStringLiteral("Google"), QStringLiteral("Google"));
    const QString defaultProvider = settings_.value(QStringLiteral("search/provider"),
        QStringLiteral("DuckDuckGo")).toString();
    searchEngine_->setCurrentIndex(searchEngine_->findData(defaultProvider));
    if (searchEngine_->currentIndex() < 0) searchEngine_->setCurrentIndex(0);
    connect(searchEngine_, &QComboBox::currentIndexChanged, this, [this] {
        settings_.setValue(QStringLiteral("search/provider"), selectedSearchEngine());
    });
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

    addButton(QStringLiteral("◉"), QStringLiteral("New private tab"), [this] {
        createTab(QUrl(QStringLiteral("about:blank")), true);
    });

    progress_ = new QProgressBar(this);
    progress_->setRange(0, 100);
    progress_->setTextVisible(false);
    progress_->setMaximumWidth(180);
    progress_->hide();
    statusBar()->addPermanentWidget(progress_);

    auto *historyMenu = menuBar()->addMenu(QStringLiteral("History"));
    QAction *showHistoryAction = historyMenu->addAction(QStringLiteral("Show history"));
    connect(showHistoryAction, &QAction::triggered, this, &BrowserWindow::showHistory);

    QAction *clearBrowsingDataAction = historyMenu->addAction(
        QStringLiteral("Clear cookies, cache and history…"));
    connect(clearBrowsingDataAction, &QAction::triggered, this, [this] {
        const QMessageBox::StandardButton answer = QMessageBox::question(
            this, QStringLiteral("Clear browsing data"),
            QStringLiteral("Delete saved cookies, cached web files and browsing history? "
                           "Your bookmarks and browser settings will be kept."),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Yes) {
            return;
        }
        profile_->cookieStore()->deleteAllCookies();
        profile_->clearHttpCache();
        profile_->clearAllVisitedLinks();
        const bool historyCleared = store_.clearHistory();
        statusBar()->showMessage(historyCleared
            ? QStringLiteral("Cookies, cache and history clearing requested")
            : QStringLiteral("Browser data partly cleared; history could not be cleared"),
            6000);
    });

    auto *bookmarksMenu = menuBar()->addMenu(QStringLiteral("Bookmarks"));
    QAction *showBookmarksAction = bookmarksMenu->addAction(QStringLiteral("Show bookmarks"));
    connect(showBookmarksAction, &QAction::triggered, this, &BrowserWindow::showBookmarks);

    auto *settingsMenu = menuBar()->addMenu(QStringLiteral("Settings"));
    QAction *settingsAction = settingsMenu->addAction(QStringLiteral("Browser settings…"));
    connect(settingsAction, &QAction::triggered, this, &BrowserWindow::showSettings);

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
        saveSession();
    });
    connect(tabs_, &QTabWidget::currentChanged,
            this, [this](int) {
                updateWindowTitle();
                saveSession();
            });

    auto *newTabAction = new QAction(this);
    newTabAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+T")));
    connect(newTabAction, &QAction::triggered, this, [this] { createTab(); });
    addAction(newTabAction);

    auto *newPrivateTabAction = new QAction(this);
    newPrivateTabAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+N")));
    connect(newPrivateTabAction, &QAction::triggered, this, [this] {
        createTab(QUrl(QStringLiteral("about:blank")), true);
    });
    addAction(newPrivateTabAction);

    auto *closeTabAction = new QAction(this);
    closeTabAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+W")));
    connect(closeTabAction, &QAction::triggered, this, [this] {
        if (tabs_->count() > 0) tabs_->tabCloseRequested(tabs_->currentIndex());
    });
    addAction(closeTabAction);

    auto addShortcut = [this](const QKeySequence &sequence,
                              const std::function<void()> &callback) {
        auto *action = new QAction(this);
        action->setShortcut(sequence);
        connect(action, &QAction::triggered, this, callback);
        addAction(action);
    };
    addShortcut(QKeySequence(QStringLiteral("Ctrl+L")), [this] {
        addressBar_->setFocus();
        addressBar_->selectAll();
    });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+R")), [this] {
        if (currentView()) currentView()->reload();
    });
    addShortcut(QKeySequence(QStringLiteral("Alt+Left")), [this] {
        if (currentView()) currentView()->back();
    });
    addShortcut(QKeySequence(QStringLiteral("Alt+Right")), [this] {
        if (currentView()) currentView()->forward();
    });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+Tab")), [this] {
        if (tabs_->count() > 1)
            tabs_->setCurrentIndex((tabs_->currentIndex() + 1) % tabs_->count());
    });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+Tab")), [this] {
        if (tabs_->count() > 1)
            tabs_->setCurrentIndex((tabs_->currentIndex() + tabs_->count() - 1) % tabs_->count());
    });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+F")), [this] { findInPage(); });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+0")), [this] {
        if (currentView()) currentView()->setZoomFactor(1.0);
    });
    addShortcut(QKeySequence::ZoomIn, [this] {
        if (currentView())
            currentView()->setZoomFactor(qMin(3.0, currentView()->zoomFactor() + 0.1));
    });
    addShortcut(QKeySequence::ZoomOut, [this] {
        if (currentView())
            currentView()->setZoomFactor(qMax(0.5, currentView()->zoomFactor() - 0.1));
    });

    auto *viewMenu = menuBar()->addMenu(QStringLiteral("View"));
    QAction *findAction = viewMenu->addAction(QStringLiteral("Find in page"));
    findAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+F")));
    connect(findAction, &QAction::triggered, this, &BrowserWindow::findInPage);
    QAction *zoomInAction = viewMenu->addAction(QStringLiteral("Zoom in"));
    zoomInAction->setShortcut(QKeySequence::ZoomIn);
    connect(zoomInAction, &QAction::triggered, this, [this] {
        if (currentView())
            currentView()->setZoomFactor(qMin(3.0, currentView()->zoomFactor() + 0.1));
    });
    QAction *zoomOutAction = viewMenu->addAction(QStringLiteral("Zoom out"));
    zoomOutAction->setShortcut(QKeySequence::ZoomOut);
    connect(zoomOutAction, &QAction::triggered, this, [this] {
        if (currentView())
            currentView()->setZoomFactor(qMax(0.5, currentView()->zoomFactor() - 0.1));
    });
    QAction *zoomResetAction = viewMenu->addAction(QStringLiteral("Reset zoom"));
    zoomResetAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+0")));
    connect(zoomResetAction, &QAction::triggered, this, [this] {
        if (currentView()) currentView()->setZoomFactor(1.0);
    });

    QString homepage = settings_.value(QStringLiteral("browser/homepage"),
        QStringLiteral("https://duckduckgo.com/")).toString();
    QUrl home(homepage);
    if (!home.isValid() || home.host().isEmpty() ||
        (home.scheme() != QStringLiteral("http") && home.scheme() != QStringLiteral("https"))) {
        home = QUrl(QStringLiteral("https://duckduckgo.com/"));
    }
    const QStringList savedTabs = settings_.value(QStringLiteral("session/urls")).toStringList();
    int restored = 0;
    for (const QString &savedUrl : savedTabs) {
        const QUrl candidate(savedUrl);
        if (candidate.isValid() && !candidate.host().isEmpty() &&
            (candidate.scheme() == QStringLiteral("http") ||
             candidate.scheme() == QStringLiteral("https"))) {
            createTab(candidate);
            ++restored;
        }
    }
    if (restored == 0) {
        createTab(home);
    } else {
        const int savedIndex = settings_.value(QStringLiteral("session/currentIndex"), 0).toInt();
        tabs_->setCurrentIndex(qBound(0, savedIndex, tabs_->count() - 1));
    }
}

void BrowserWindow::saveSession()
{
    if (tabs_ == nullptr) {
        return;
    }
    QStringList urls;
    int selectedIndex = 0;
    for (int i = 0; i < tabs_->count(); ++i) {
        auto *view = qobject_cast<QWebEngineView *>(tabs_->widget(i));
        if (view == nullptr || view->property("giriPrivateMode").toBool()) {
            continue;
        }
        const QUrl url = view->url();
        if (!url.isValid() || url.host().isEmpty() ||
            (url.scheme() != QStringLiteral("http") &&
             url.scheme() != QStringLiteral("https"))) {
            continue;
        }
        if (i == tabs_->currentIndex()) {
            selectedIndex = urls.size();
        }
        urls.append(historySafeUrl(url).toString(QUrl::FullyEncoded));
    }
    if (!urls.isEmpty()) {
        selectedIndex = qBound(0, selectedIndex, urls.size() - 1);
    } else {
        selectedIndex = 0;
    }
    settings_.setValue(QStringLiteral("session/urls"), urls);
    settings_.setValue(QStringLiteral("session/currentIndex"), selectedIndex);
    settings_.sync();
}

void BrowserWindow::closeEvent(QCloseEvent *event)
{
    saveSession();
    QMainWindow::closeEvent(event);
}

void BrowserWindow::findInPage()
{
    if (currentView() == nullptr) {
        return;
    }
    bool accepted = false;
    const QString term = QInputDialog::getText(
        this, QStringLiteral("Find in page"), QStringLiteral("Find:"),
        QLineEdit::Normal, QString(), &accepted);
    if (accepted && !term.trimmed().isEmpty()) {
        currentView()->findText(term);
    }
}

QWebEngineView *BrowserWindow::currentView() const
{
    return qobject_cast<QWebEngineView *>(tabs_->currentWidget());
}

void BrowserWindow::createTab(const QUrl &url, bool privateMode)
{
    auto *view = new QWebEngineView(tabs_);
    QWebEngineProfile *tabProfile = profile_;
    if (privateMode) {
        // An unnamed profile is off-the-record: cookies, cache and site storage
        // are memory-only and are discarded when this private tab is closed.
        tabProfile = new QWebEngineProfile();
        tabProfile->setPersistentCookiesPolicy(QWebEngineProfile::NoPersistentCookies);
        tabProfile->settings()->setAttribute(
            QWebEngineSettings::LocalContentCanAccessFileUrls, false);
        tabProfile->settings()->setAttribute(
            QWebEngineSettings::LocalContentCanAccessRemoteUrls, false);
        tabProfile->settings()->setAttribute(
            QWebEngineSettings::JavascriptCanOpenWindows, false);
        tabProfile->settings()->setAttribute(
            QWebEngineSettings::JavascriptCanAccessClipboard, false);
        connect(tabProfile, &QWebEngineProfile::downloadRequested,
                this, &BrowserWindow::handleDownload);
    }
    auto *page = new SafeWebPage(tabProfile, view);
    if (privateMode) {
        // Keep the profile alive for the page lifetime; it is destroyed only
        // after QWebEnginePage has finished its own destruction.
        tabProfile->setParent(page);
        view->setProperty("giriPrivateMode", true);
    }
    view->setPage(page);
    connect(page, &QWebEnginePage::featurePermissionRequested, this,
        [this, page](const QUrl &origin, QWebEnginePage::Feature feature) {
            QMessageBox prompt(this);
            prompt.setIcon(QMessageBox::Question);
            prompt.setWindowTitle(QStringLiteral("Website permission"));
            prompt.setText(QStringLiteral("%1 requests %2.")
                .arg(origin.toDisplayString(), permissionName(feature)));
            prompt.setInformativeText(QStringLiteral("Allow this request for this page session?"));
            QPushButton *allow = prompt.addButton(QStringLiteral("Allow once"), QMessageBox::AcceptRole);
            prompt.addButton(QStringLiteral("Deny"), QMessageBox::RejectRole);
            prompt.setDefaultButton(qobject_cast<QPushButton *>(prompt.buttons().last()));
            prompt.exec();
            page->setFeaturePermission(origin, feature,
                prompt.clickedButton() == allow
                    ? QWebEnginePage::PermissionGrantedByUser
                    : QWebEnginePage::PermissionDeniedByUser);
        });
    const int index = tabs_->addTab(view, privateMode
        ? QStringLiteral("Private Tab") : QStringLiteral("New Tab"));
    tabs_->setCurrentIndex(index);

    connect(view, &QWebEngineView::titleChanged, this, [this, view](const QString &title) {
        const int tabIndex = tabs_->indexOf(view);
        if (tabIndex >= 0) {
            const QString tabTitle = title.isEmpty()
                ? QStringLiteral("New Tab") : title.left(32);
            tabs_->setTabText(tabIndex, view->property("giriPrivateMode").toBool()
                ? QStringLiteral("Private · ") + tabTitle : tabTitle);
            tabs_->setTabToolTip(tabIndex, title);
        }
        updateWindowTitle();
    });
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) {
            updateAddressBar(changedUrl);
        }
        if (!view->property("giriPrivateMode").toBool()) {
            saveSession();
        }
    });
    connect(view, &QWebEngineView::iconChanged, this, [this, view] {
        const int tabIndex = tabs_->indexOf(view);
        if (tabIndex >= 0) tabs_->setTabIcon(tabIndex, view->icon());
    });
    connect(view, &QWebEngineView::loadStarted, this, [this, view] {
        if (view == currentView()) progress_->show();
    });
    connect(view, &QWebEngineView::loadProgress, this, [this, view](int value) {
        if (view == currentView()) progress_->setValue(value);
    });
    connect(view, &QWebEngineView::loadFinished, this, [this, view](bool ok) {
        if (view == currentView()) progress_->hide();
        if (ok && !view->property("giriPrivateMode").toBool() &&
            view->url().scheme() != QStringLiteral("about")) {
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
    const QUrl destination = resolveAddressInput(providerFromName(selectedSearchEngine()), input);
    if (!destination.isValid() || destination.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("Enter a valid HTTP or HTTPS address, or a search query."), 5000);
        return;
    }
    currentView()->load(destination);
}

QUrl BrowserWindow::searchUrl(const QString &query) const
{
    return ::searchUrl(providerFromName(selectedSearchEngine()), query);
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
    const QString mode = currentView() != nullptr &&
        currentView()->property("giriPrivateMode").toBool()
        ? QStringLiteral(" [Private]") : QString();
    setWindowTitle(title + mode + QStringLiteral(" — Giri Browser"));
}

void BrowserWindow::addBookmark()
{
    if (currentView() == nullptr || currentView()->url().isEmpty()) {
        return;
    }
    if (currentView()->property("giriPrivateMode").toBool()) {
        statusBar()->showMessage(
            QStringLiteral("Bookmarks are disabled in private tabs"), 4000);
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
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Browsing history"));
    dialog.resize(720, 480);
    auto *layout = new QVBoxLayout(&dialog);
    auto *list = new QListWidget(&dialog);
    const QList<HistoryEntry> entries = store_.history();
    for (const HistoryEntry &entry : entries) {
        auto *item = new QListWidgetItem(entry.title.isEmpty()
            ? entry.url.toDisplayString() : entry.title + QStringLiteral(" — ") + entry.url.toDisplayString());
        item->setData(Qt::UserRole, entry.url);
        list->addItem(item);
    }
    layout->addWidget(list);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto *clear = buttons->addButton(QStringLiteral("Clear history"), QDialogButtonBox::DestructiveRole);
    layout->addWidget(buttons);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, [this, &dialog](QListWidgetItem *item) {
        openCurrentUrl(item->data(Qt::UserRole).toUrl());
        dialog.accept();
    });
    connect(clear, &QPushButton::clicked, &dialog, [this, &dialog] {
        if (QMessageBox::question(this, QStringLiteral("Clear history"),
                QStringLiteral("Delete all browsing history?")) == QMessageBox::Yes) {
            if (store_.clearHistory()) statusBar()->showMessage(QStringLiteral("History cleared"), 3000);
            dialog.accept();
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void BrowserWindow::showBookmarks()
{
    const QList<BookmarkEntry> entries = store_.bookmarks();
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Bookmarks"));
    dialog.resize(640, 420);
    auto *layout = new QVBoxLayout(&dialog);
    auto *list = new QListWidget(&dialog);
    for (const BookmarkEntry &entry : entries) {
        auto *item = new QListWidgetItem(entry.title.isEmpty()
            ? entry.url.toDisplayString() : entry.title + QStringLiteral(" — ") + entry.url.toDisplayString());
        item->setData(Qt::UserRole, entry.url);
        list->addItem(item);
    }
    layout->addWidget(list);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto *remove = buttons->addButton(QStringLiteral("Remove bookmark"), QDialogButtonBox::DestructiveRole);
    layout->addWidget(buttons);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, [this, &dialog](QListWidgetItem *item) {
        openCurrentUrl(item->data(Qt::UserRole).toUrl());
        dialog.accept();
    });
    connect(remove, &QPushButton::clicked, &dialog, [this, list] {
        QListWidgetItem *item = list->currentItem();
        if (item != nullptr && store_.removeBookmark(item->data(Qt::UserRole).toUrl())) {
            delete list->takeItem(list->row(item));
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void BrowserWindow::showSettings()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Giri Browser settings"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *form = new QFormLayout();
    auto *provider = new QComboBox(&dialog);
    provider->addItem(QStringLiteral("DuckDuckGo"), QStringLiteral("DuckDuckGo"));
    provider->addItem(QStringLiteral("Google"), QStringLiteral("Google"));
    provider->setCurrentIndex(qMax(0, provider->findData(selectedSearchEngine())));
    auto *homepage = new QLineEdit(settings_.value(QStringLiteral("browser/homepage"),
        QStringLiteral("https://duckduckgo.com/")).toString(), &dialog);
    auto *downloads = new QLineEdit(settings_.value(QStringLiteral("downloads/directory"),
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)).toString(), &dialog);
    auto *browse = new QPushButton(QStringLiteral("Choose…"), &dialog);
    auto *downloadRow = new QWidget(&dialog);
    auto *downloadLayout = new QHBoxLayout(downloadRow);
    downloadLayout->setContentsMargins(0, 0, 0, 0);
    downloadLayout->addWidget(downloads);
    downloadLayout->addWidget(browse);
    form->addRow(QStringLiteral("Default search provider"), provider);
    form->addRow(QStringLiteral("Homepage"), homepage);
    form->addRow(QStringLiteral("Download directory"), downloadRow);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(browse, &QPushButton::clicked, &dialog, [&dialog, downloads] {
        const QString chosen = QFileDialog::getExistingDirectory(&dialog,
            QStringLiteral("Choose download directory"), downloads->text());
        if (!chosen.isEmpty()) downloads->setText(chosen);
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;

    const QUrl home(homepage->text().trimmed());
    const QFileInfo directory(downloads->text().trimmed());
    if (!home.isValid() || home.host().isEmpty() ||
        (home.scheme() != QStringLiteral("https") && home.scheme() != QStringLiteral("http")) ||
        !directory.isDir()) {
        QMessageBox::warning(this, QStringLiteral("Settings"),
            QStringLiteral("Use an HTTP or HTTPS homepage and an existing download directory."));
        return;
    }
    settings_.setValue(QStringLiteral("search/provider"), provider->currentData().toString());
    settings_.setValue(QStringLiteral("browser/homepage"), home.toString(QUrl::FullyEncoded));
    settings_.setValue(QStringLiteral("downloads/directory"), directory.absoluteFilePath());
    searchEngine_->setCurrentIndex(searchEngine_->findData(provider->currentData()));
    settings_.sync();
    statusBar()->showMessage(QStringLiteral("Settings saved"), 3000);
}

void BrowserWindow::openCurrentUrl(const QUrl &url)
{
    if (currentView() != nullptr && url.isValid() &&
        (url.scheme() == QStringLiteral("http") || url.scheme() == QStringLiteral("https"))) {
        currentView()->load(url);
    }
}

void BrowserWindow::handleDownload(QWebEngineDownloadRequest *download)
{
    if (download == nullptr) {
        return;
    }
    const QString defaultDirectory = settings_.value(QStringLiteral("downloads/directory"),
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)).toString();
    const QString destination = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save download"),
        collisionSafeDownloadPath(defaultDirectory, download->downloadFileName()));
    if (destination.isEmpty()) {
        download->cancel();
        return;
    }
    const QFileInfo fileInfo(destination);
    if (fileInfo.isDir() || fileInfo.fileName().isEmpty()) {
        download->cancel();
        QMessageBox::warning(this, QStringLiteral("Download"),
            QStringLiteral("Choose a file path, not a directory."));
        return;
    }
    if (fileInfo.exists() && QMessageBox::question(this, QStringLiteral("Replace file?"),
            QStringLiteral("A file with this name already exists. Replace it?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        download->cancel();
        return;
    }
    download->setDownloadDirectory(fileInfo.absolutePath());
    download->setDownloadFileName(fileInfo.fileName());
    download->accept();
    connect(download, &QWebEngineDownloadRequest::receivedBytesChanged, this, [this, download] {
        const qint64 total = download->totalBytes();
        if (total > 0) {
            statusBar()->showMessage(QStringLiteral("Downloading %1 — %2%")
                .arg(download->downloadFileName())
                .arg((download->receivedBytes() * 100) / total));
        }
    });
    connect(download, &QWebEngineDownloadRequest::stateChanged, this, [this, download] {
        if (download->state() == QWebEngineDownloadRequest::DownloadCompleted) {
            statusBar()->showMessage(QStringLiteral("Download complete: ") + download->downloadFileName(), 5000);
        } else if (download->state() == QWebEngineDownloadRequest::DownloadInterrupted) {
            statusBar()->showMessage(QStringLiteral("Download failed: ") + download->interruptReasonString(), 10000);
        } else if (download->state() == QWebEngineDownloadRequest::DownloadCancelled) {
            statusBar()->showMessage(QStringLiteral("Download cancelled"), 3000);
        }
    });
}
