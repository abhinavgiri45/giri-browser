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
| C++ build | PASS | GitHub Actions run 51752842543 configured with Debian 12, GCC 12.2, Qt 6.4.2 and built all 9 Ninja steps. |
| Debian package build | PASS | GitHub Actions run 51753092064 generated `giri-browser_0.1.0_amd64.deb` and uploaded the artifact. |
| Debian package install and installed icon paths | NOT VERIFIED | The next CI revision adds installation and filesystem checks; that run is pending. |
| Browser integration, real sites, downloads | NOT VERIFIED | No runnable Qt WebEngine build is available in this environment. |
| Automated tests | FAIL | The repository has no CTest suite or test targets yet. |
| Chromium version/security patch provenance | BLOCKED | Must be established for the actual shipped Debian runtime. |
| Chromium sandbox | BLOCKED | Requires runtime verification on the supported Giri OS kernel/session. |
| TLS invalid-certificate behavior | NOT VERIFIED | No certificate test coverage exists. |
| Permission UI and decisions | NOT IMPLEMENTED | No origin-aware permission manager is present. |
| Private profile isolation | NOT IMPLEMENTED | Existing browser uses a persistent profile. |
| X11 and Intel HD 2000 validation | BLOCKED | Target hardware/session is not available here. |
| Icon in installed shell/taskbar | NOT VERIFIED | Desktop entry and icon theme files are installed by configuration; visual install verification requires Debian desktop. |
| License and artwork redistribution terms | BLOCKED | The repository and supplied icon do not include license/ownership terms. Package metadata records this gap. |

## Current implementation limits

This is a small MVP with tabs, address/search navigation, DuckDuckGo and Google selection, SQLite bookmarks/history, and a save-location prompt for downloads. It does not yet implement tab groups, pinning, profiles, private browsing, session recovery, a download manager, permission controls, settings, tracking protection, extension execution, or synchronization. The current bookmark/history UI is basic and not a production browser library manager.

No password manager is implemented. The application does not claim Chrome Sync, Google Safe Browsing, Chrome extension compatibility, complete ad blocking, or malware scanning.

## Build identity

- Project version: 0.1.0
- CI compiler: GCC 12.2.0. CI Qt and Qt WebEngine packages: Debian 12's Qt 6.4.2 / Qt WebEngine 6.4.2-final+dfsg-1. Chromium base/security patch revision: NOT VERIFIED.
- Debian package SHA-256: not available until a package is built.
- CI run: inspect the branch Actions results before treating the package as build evidence.
