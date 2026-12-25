# Release status — 0.1.0

## Verdict

**NOT READY — RELEASE BLOCKED.** This checkout adds application icon integration and Debian packaging configuration to the existing MVP. It does not close the browser's security, functionality, test, or target-environment release gates.

## Implemented in this change

- The user-provided 1254×1254 PNG is preserved as `assets/giri-browser.png` and embedded as the Qt application/window icon.
- 48, 64, 128, 256, and 512 pixel PNGs are installed in the matching freedesktop hicolor application-icon directories.
- The desktop entry references the same `giri-browser` icon name and registers HTTP, HTTPS, and HTML MIME types.
- CMake installs the executable to `/usr/bin` by default and configures a Debian amd64 package with Qt WebEngine and SQLite runtime dependencies.
- CI is configured to build and upload a Debian package and checksum artifact. A configured workflow is not evidence of a successful run.

## Release-gate evidence

| Check | State | Evidence / limitation |
|---|---|---|
| Existing authorized branch | PASS | Local checkout is `feat/m0-webengine-feasibility`, tracking `origin/feat/m0-webengine-feasibility`. |
| Source icon preserved | PASS | Copied directly from the user-provided PNG; generated sizes are resampled from it without overlays. |
| C++ build | PASS | GitHub Actions run 51757439255 configured and built on Debian 12 with GCC 12.2.0 and Qt 6.4.2. |
| CTest | PASS | Run 51757439255 passed `giri-browser-tests`; eight test slots cover search/address parsing, history redaction, bookmark/history lifecycle/reopen, SQLite open failure, download collisions, and settings persistence. |
| Debian package build | PASS | GitHub Actions run 51757439255 generated and uploaded `giri-browser_0.1.0_amd64.deb`. |
| Debian package install/remove/reinstall and installed icon paths | PASS | Run 51757439255 installed the package, checked the executable/desktop/icons, removed it, checked binary removal, reinstalled, and checked the binary. This is a container, not clean desktop-session validation. |
| Browser integration, real sites, downloads | NOT VERIFIED | CI builds and installs the app, but no website navigation or download has been tested in a running browser. |
| Automated tests | PASS | Seven QtTest test slots passed in CI; no WebEngine integration tests exist yet. |
| Chromium version/security patch provenance | BLOCKED | Must be established for the actual shipped Debian runtime. |
| Chromium sandbox | BLOCKED | Requires runtime verification on the supported Giri OS kernel/session. |
| TLS invalid-certificate behavior | NOT VERIFIED | No certificate test coverage exists. |
| Permission UI and decisions | NOT VERIFIED | Implemented allow-once/deny prompts for supported Qt WebEngine feature requests with origin shown; graphical behavior is untested. |
| Private profile isolation | NOT IMPLEMENTED | Existing browser uses a persistent profile. |
| X11 and Intel HD 2000 validation | BLOCKED | Target hardware/session is not available here. |
| Icon in installed shell/taskbar | NOT VERIFIED | Desktop entry and icon theme files are installed by configuration; visual install verification requires Debian desktop. |
| License and artwork redistribution terms | BLOCKED | The repository and supplied icon do not include license/ownership terms. Package metadata records this gap. |
| Formal SBOM and third-party license inventory | BLOCKED | The direct dependencies are listed in [third-party status](THIRD_PARTY.md), but no complete SPDX/CycloneDX inventory or verified license bundle exists. |

## Current implementation limits

This remains an MVP with tabs, address/search navigation, DuckDuckGo and Google, SQLite bookmarks/history, basic saved settings, origin-labelled permission prompts, and download destination/progress UI. It does not implement tab groups, pinning, profiles, private browsing, session recovery, a full download manager, persistent permission management, tracking protection, extension execution, or synchronization. The bookmark/history UI is basic and is not a production browser library manager.

No password manager is implemented. The application does not claim Chrome Sync, Google Safe Browsing, Chrome extension compatibility, complete ad blocking, or malware scanning.

## Build identity

- Project version: 0.1.0
- CI compiler: GCC 12.2.0. CI Qt and Qt WebEngine packages: Debian 12's Qt 6.4.2 / Qt WebEngine 6.4.2-final+dfsg-1. Chromium base/security patch revision: NOT VERIFIED.
- Debian package SHA-256: `4b160de69098ebedd965af0172b36d132dba2bdc2cd950c1c399d72d5a8203bd`.
- CI run: [Native build #24](https://github.com/abhinavgiri45/giri-browser/actions/runs/51757439255).
- CI artifact: `giri-browser-debian12-amd64` (run 51757439255; GitHub Actions retention applies).
