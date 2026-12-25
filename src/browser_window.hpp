#pragma once

#include "browser_store.hpp"

#include <QMainWindow>
#include <QCloseEvent>
#include <QPointer>
#include <QSettings>

class QComboBox;
class QLineEdit;
class QProgressBar;
class QTabWidget;
class QWebEngineDownloadRequest;
class QWebEngineProfile;
class QWebEngineView;

class BrowserWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit BrowserWindow(QWidget *parent = nullptr);
    ~BrowserWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QWebEngineView *currentView() const;
    void createTab(const QUrl &url = QUrl(QStringLiteral("about:blank")), bool privateMode = false);
    void navigateFromAddressBar();
    void navigate(const QString &input);
    void updateAddressBar(const QUrl &url);
    void updateWindowTitle();
    void addBookmark();
    void showHistory();
    void showBookmarks();
    void showSettings();
    void openCurrentUrl(const QUrl &url);
    void handleDownload(QWebEngineDownloadRequest *download);
    void findInPage();
    void saveSession();
    QUrl searchUrl(const QString &query) const;
    QString selectedSearchEngine() const;

    QTabWidget *tabs_ = nullptr;
    QLineEdit *addressBar_ = nullptr;
    QComboBox *searchEngine_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QWebEngineProfile *profile_ = nullptr;
    QSettings settings_;
    BrowserStore store_;
};
