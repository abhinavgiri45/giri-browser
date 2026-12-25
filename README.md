# Giri Browser

**A native C++ browser for Giri OS.**

Giri Browser is a Qt 6 Widgets application written in C++20. Qt WebEngine supplies the Chromium-based page renderer; SQLite stores local bookmarks and browsing history.

## Current development build

The development branch now includes:

- HTTP/HTTPS navigation and address-bar searches.
- DuckDuckGo and Google search-provider selection.
- Multiple movable tabs, back/forward, reload, stop and configurable homepage.
- Private tabs backed by separate off-the-record WebEngine profiles.
- SQLite bookmarks and history, with removal and clear controls.
- Download destination selection, collision-safe filenames and progress/status feedback.
- Saved homepage, search provider and download-directory settings.
- Best-effort clearing of cookies, HTTP cache, visited-link state and local history.
- Session recovery for up to 20 regular tabs. Session URLs are redacted before being saved; private tabs are excluded.
- Find in page, zoom controls and common navigation/tab keyboard shortcuts.

This is a **functional development build**, not a production-ready or security-certified browser. A passing build does not prove that web pages, downloads, permissions, sandboxing or private-profile teardown work correctly at runtime.

## Keyboard shortcuts

| Shortcut | Action |
|---|---|
| Ctrl+L | Focus and select the address bar |
| Ctrl+T | New tab |
| Ctrl+Shift+N | New private tab |
| Ctrl+W | Close current tab |
| Ctrl+Tab / Ctrl+Shift+Tab | Next / previous tab |
| Ctrl+R | Reload |
| Alt+Left / Alt+Right | Back / forward |
| Ctrl+F | Find in page |
| Ctrl+Plus / Ctrl+Minus | Zoom in / out |
| Ctrl+0 | Reset zoom |

## Build on Debian 12

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-webengine-dev libsqlite3-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/giri-browser
```

Create a Debian package:

```sh
cpack --config build/CPackConfig.cmake -G DEB -B build/packages
sha256sum build/packages/*.deb
```

## Important limitations

- No password manager, autofill, extension runtime, sync, tab groups, profiles UI or persistent permission manager.
- No complete download manager, download scanning or built-in malware protection.
- Clear browsing data does not guarantee removal of all local storage, IndexedDB, service-worker data, DNS/network caches, backups or forensic traces.
- Private browsing does not hide activity from websites, network providers, DNS resolvers or the operating system. Files deliberately downloaded remain on disk.
- The app relies on Qt WebEngine's certificate handling; certificate-error behavior has not been independently tested.
- The Chromium sandbox, real website navigation, private-profile isolation and graphical desktop launch require runtime verification.
- Debian 12's packaged Qt WebEngine version and Chromium security-patch provenance must be reviewed before distribution.
- Project licensing, artwork rights and a complete machine-readable SBOM still need to be finalized.

See `docs/RELEASE_STATUS.md`, `docs/SECURITY.md`, `docs/PRIVACY.md` and `docs/TESTING.md`.