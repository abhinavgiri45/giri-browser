# Architecture (implemented MVP)

The application is a single C++20 Qt Widgets executable. `BrowserWindow` owns the tab widget, navigation controls, one persistent `QWebEngineProfile`, and the simple bookmark/history views. Each tab is a `QWebEngineView` with a `QWebEnginePage` bound to that profile. Search URLs are generated with `QUrlQuery`. `BrowserStore` wraps SQLite prepared statements for history and bookmarks. Downloads use Qt WebEngine's download request and ask the user for a destination.

The supplied app icon is embedded through `resources/giri-browser.qrc`; the same artwork is installed as freedesktop hicolor assets. CMake builds and installs the application and creates a Debian package.

The current code does not yet have the proposed engine adapter boundary, migrations, profiles, private contexts, session model, permission service, or background database worker. Qt WebEngine types are used directly by the window implementation.
