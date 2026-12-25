# Giri Browser

**A native browser application for Giri OS.**

Giri Browser is developed as a C++20 / Qt 6 Widgets application using Qt WebEngine (Chromium) for web rendering.

## Development status

The `feat/m0-webengine-feasibility` branch contains an early native MVP, not a production-ready browser release. Debian 12 deployment, Chromium security maintenance, sandbox verification, and target-hardware testing remain release gates.

The supplied blue glass globe is the application icon. Its original 1254×1254 PNG is embedded in the application; standard hicolor PNG sizes are installed for Linux desktop shells. The same icon is referenced by the desktop launcher and Debian package.

## MVP features

- Chromium-based web rendering through Qt WebEngine.
- Built-in search-engine selector: **DuckDuckGo** and **Google**.
- Address bar for website addresses and search queries.
- Multiple tabs, back, forward, reload, and home.
- SQLite-backed bookmarks and history with remove/clear controls.
- Download destination prompt, collision-safe default naming, and progress status.
- Saved search-provider, homepage, and download-directory settings.
- Clear cookies, HTTP cache, visited-link state, and local history while retaining bookmarks/settings (not a complete site-data wipe).
- Private tabs use separate off-the-record WebEngine profiles; private browsing does not add visited pages to local history or bookmarks.
- Origin-labelled allow-once/deny prompts for supported WebEngine permissions.
- Local-file and unsupported top-level URL schemes blocked.
- Persistent Qt WebEngine profile data.

## Build on Debian 12

Install dependencies:

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-webengine-dev libsqlite3-dev
```

Configure, build, and run:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/giri-browser
```

Build a Debian package after the application build:

```sh
cpack --config build/CPackConfig.cmake -G DEB -B build/packages
sha256sum build/packages/*.deb
```

The package uses `/usr/bin`, installs a desktop entry and hicolor icons, and declares Qt WebEngine and SQLite runtime dependencies. CI installs, removes, and reinstalls it in a Debian 12 container. Desktop-shell icon rendering and graphical browser launch have not been validated on a genuine desktop session.

The exact Qt WebEngine package and Chromium security revision in the target image must be reviewed before distribution. Do not disable Chromium sandboxing to work around runtime problems.

## Not implemented yet

- Advanced site-data clearing beyond the documented cookie/cache/history controls.
- Password storage or autofill.
- Extension support.
- Sync.
- Persistent permission management and advanced tracking protection.
- Verified sandbox, certificate-policy and target-hardware evidence.

Private tabs keep cookies, cache and site storage in an off-the-record profile that is discarded when the tab closes. Downloads deliberately remain on disk if saved, and private mode does not hide activity from websites, network providers, DNS resolvers, or the operating system. Do not use it as anonymity protection. Passwords and tokens are not implemented and are not stored by this MVP. Google and DuckDuckGo are search providers, not offline services. Chrome Sync, Google Safe Browsing and Chrome extension compatibility are not provided.

See [M0 feasibility assessment](docs/M0_FEASIBILITY.md) and [architecture decisions](docs/DECISIONS.md).

Current implementation and validation details are in [architecture](docs/ARCHITECTURE.md), [user guide](docs/USER_GUIDE.md), [privacy behavior](docs/PRIVACY.md), [security status](docs/SECURITY.md), [threat model](docs/THREAT_MODEL.md), [test evidence](docs/TESTING.md), and [release status](docs/RELEASE_STATUS.md). The release remains blocked.
