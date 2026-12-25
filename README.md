# Giri Browser

**A native browser application for Giri OS.**

Giri Browser is developed as a C++20 / Qt 6 Widgets application using Qt WebEngine (Chromium) for web rendering.

## Development status

The `feat/m0-webengine-feasibility` branch contains the first native MVP implementation. It is an early development build, not a production-ready browser release. Debian 12 deployment, Chromium security maintenance, sandbox verification, and target-hardware testing remain release gates.

## MVP features

- Chromium-based web rendering through Qt WebEngine.
- Built-in search-engine selector: **DuckDuckGo** and **Google**.
- Address bar for website addresses and search queries.
- Multiple tabs, back, forward, reload, and home.
- SQLite-backed bookmarks and browsing history.
- Download destination prompt.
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
./build/giri-browser
```

The exact Qt WebEngine package and Chromium security revision in the target image must be reviewed before distribution. Do not disable Chromium sandboxing to work around runtime problems.

## Not implemented yet

- Private browsing / ephemeral profiles.
- Password storage or autofill.
- Extension support.
- Sync.
- Permission-management UI and advanced tracking protection.
- Verified sandbox, certificate-policy and target-hardware evidence.

Passwords and tokens are not implemented and are not stored by this MVP. Google and DuckDuckGo are search providers, not offline services. Chrome Sync, Google Safe Browsing and Chrome extension compatibility are not provided.

See [M0 feasibility assessment](docs/M0_FEASIBILITY.md) and [architecture decisions](docs/DECISIONS.md).
