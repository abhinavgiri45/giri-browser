# Release status — 0.1.0 development line

## Verdict

**RELEASE BLOCKED — functional development build, not production-ready.**

The project has a native C++20/Qt 6 browser shell with Chromium-based page rendering. Native build #51 passed for source commit `2834184422f9fd09b72a2f413838c684e53de493`, including session recovery and browser shortcuts. The branch-head commit `cfe1a2740a3d7cb2c3a873ff2047ec116b914fd0` contains documentation updates only.

## Implemented

- HTTP/HTTPS address navigation and DuckDuckGo/Google searches.
- Multiple tabs, tab reordering, back/forward/reload/stop/home.
- Separate off-the-record WebEngine profile per private tab; private tabs are excluded from history/bookmarks/session recovery.
- SQLite bookmarks and history with removal and clear controls.
- Download destination prompt, collision-safe suggested filename and progress/status feedback.
- Saved search provider, homepage and download directory.
- Limited cookies/cache/visited-link/history clearing.
- Session recovery for up to 20 regular tabs, with best-effort URL redaction.
- Find-in-page, zoom controls and common keyboard shortcuts.
- Debian package configuration and desktop icon/entry installation.

## Evidence

| Check | State | Evidence / limitation |
|---|---|---|
| Debian 12 C++ build | PASS | Native build #51 passed for source commit `2834184422f9fd09b72a2f413838c684e53de493`. |
| CTest | PASS | Native build #51 passed. Tests cover logic/database behavior, not WebEngine runtime. |
| Debian package install/remove/reinstall | PASS | Native build #51 passed container checks; no desktop launch. |
| Real website navigation | NOT VERIFIED | No graphical runtime evidence. |
| Downloads in running browser | NOT VERIFIED | UI/code only; no end-to-end transfer. |
| Private-profile isolation/teardown | NOT VERIFIED | Off-the-record profile code exists; runtime behavior untested. |
| Session restore/crash recovery | NOT VERIFIED | URL snapshot code exists; normal/crash recovery tests pending. |
| Chromium sandbox | BLOCKED | Must be verified on the supported Giri OS kernel/session; do not disable it. |
| TLS certificate rejection | NOT VERIFIED | Default Qt WebEngine behavior is relied on, not tested. |
| Qt WebEngine security patch provenance | BLOCKED | Debian Bookworm package version and exact Chromium/backport lineage must be established. |
| Genuine X11 and Intel HD 2000 | BLOCKED | Target desktop/hardware validation not performed. |
| Project/artwork licensing and SBOM | BLOCKED | License/redistribution rights and complete machine-readable dependency inventory remain unresolved. |

## Known limitations

No password manager/autofill, extensions, sync, tab groups, profile manager, persistent permission manager, complete download manager, download scanning or built-in malware protection. Data clearing is not a complete site-data wipe. Private browsing is not anonymity protection.

## Release conditions

Do not publish a stable or security-hardened release until the engine patch set and licensing are reviewed, sandbox and TLS behavior are tested, WebEngine integration tests pass, and the browser is launched and exercised in a genuine Giri OS X11 desktop session on supported hardware. Keep the main branch unchanged until the release evidence is reviewed.