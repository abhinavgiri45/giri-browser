# Architecture

The application is a C++20 Qt Widgets executable. `BrowserWindow` owns the tab widget, navigation controls, one persistent `QWebEngineProfile`, and bookmark/history/settings dialogs. Normal tabs share the persistent profile. Each private tab receives an unnamed off-the-record `QWebEngineProfile`; its page owns the temporary profile so the profile lifetime is bounded by the page lifetime. Private tabs are excluded from SQLite history, bookmarks and session recovery.

Search and address interpretation live in `browser_logic`; `BrowserStore` wraps SQLite prepared statements for history and bookmarks. Download requests use Qt WebEngine's download API, collision-safe suggested names, a destination prompt and status feedback.

Session recovery stores up to 20 ordinary HTTP/HTTPS tab URLs in application settings. URLs are passed through `historySafeUrl` before persistence; private tabs and unsupported schemes are skipped. The saved selected-tab index is restored when the browser starts. This is a lightweight URL snapshot, not a full browser session serialization: form state, POST bodies, scroll position and private tabs are not restored.

Navigation and tab shortcuts, find-in-page and zoom controls are implemented in the window layer. Qt WebEngine types remain directly coupled to `BrowserWindow`; an engine adapter boundary, database migrations, persistent permission service and background database worker are not yet implemented.

The app icon is embedded through `resources/giri-browser.qrc` and installed as freedesktop hicolor assets. CMake builds the application and creates a Debian package. Build/package CI does not establish runtime correctness, sandbox operation or graphical desktop integration.