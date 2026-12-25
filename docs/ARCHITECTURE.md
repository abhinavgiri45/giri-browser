# Architecture (implemented MVP)

The application is a single C++20 Qt Widgets executable. `BrowserWindow` owns the tab widget, navigation controls, one persistent `QWebEngineProfile`, and bookmark/history/settings dialogs. Each tab is a `QWebEngineView` with a guarded `QWebEnginePage` bound to that profile. Search and address interpretation live in `browser_logic`; `BrowserStore` wraps SQLite prepared statements for history and bookmarks. Downloads use Qt WebEngine's download request, collision-safe default naming, and a destination prompt.

The supplied app icon is embedded through `resources/giri-browser.qrc`; the same artwork is installed as freedesktop hicolor assets. CMake builds and installs the application and creates a Debian package.

The current code does not yet have the proposed engine adapter boundary, migrations, profiles, private contexts, session model, persistent permission service, or background database worker. Permission requests are handled by an origin-labelled allow-once/deny prompt. Qt WebEngine types are still used directly by the window implementation.
