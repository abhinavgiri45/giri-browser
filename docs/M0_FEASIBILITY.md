# M0 — Qt WebEngine Feasibility & Security Assessment

**Status:** IN PROGRESS — architecture is conditionally feasible; production engine approval is blocked  
**Date:** 2026-12-25  
**Target:** Giri OS (Debian 12 Bookworm AMD64, X11; Intel Core i5-2400 / 8 GB RAM / Intel HD 2000)  
**Branch:** `feat/m0-webengine-feasibility`

## 1. Executive decision

**Conditional GO for a contained prototype. NO-GO for production/release approval at this stage.**

Qt WebEngine remains a reasonable integration candidate for a native C++20 browser shell because it exposes a Qt API around Chromium. However, the stock Debian 12 package is not yet an acceptable production decision by itself. The Bookworm package index identifies Qt WebEngine as **6.4.2-final+dfsg-1**, while the current Qt release information describes a newer independently versioned WebEngine release stream. We have not yet demonstrated a maintained, reproducible Qt/WebEngine delivery path that runs on the exact Debian 12 target without weakening Chromium sandboxing.

This is a feasibility decision, not a claim that Qt WebEngine 6.4.2 is exploitable or that a newer binary will run on Bookworm. Those questions require package-level patch inspection and target-runtime tests.

## 2. Evidence reviewed

| Area | Evidence | What it establishes |
|---|---|---|
| Bookworm package | [Debian package index](https://packages.debian.org/bookworm/libs/libqt6webenginecore6) | Bookworm lists `libqt6webenginecore6` as `6.4.2-final+dfsg-1`. |
| Debian browser-engine maintenance | [Debian 12 release notes](https://www.debian.org/releases/bookworm/amd64/release-notes.en.pdf) | Debian documents the difficulty of maintaining browser engines with backported fixes and recommends Firefox/Chromium for general browsing. This is a general warning, not a package-specific verdict on Qt WebEngine. |
| Qt release cadence | [Qt WebEngine release cadence](https://www.qt.io/blog/new-release-cadence-for-qt-webengine-and-qt-pdf) | Since the Qt 6.12 generation, WebEngine has its own release/version cadence; minor releases are roughly quarterly and patch releases are driven by relevant Chromium security fixes. |
| Qt/Chromium mapping | [Qt Chromium version table](https://wiki.qt.io/QtWebEngine/ChromiumVersions) | Qt publishes both Chromium base and security-patch versions. The current table lists WebEngine 6.140.1 as compatible with Qt 6.8+ and reports security version 158.0.8127.89. |
| Chromium-derived services | [Qt WebEngine overview](https://wiki.qt.io/QtWebEngine) | Qt WebEngine is not Google Chrome; Chrome Sync and Google Safe Browsing APIs are not included as built-in services. |
| Sandbox requirements | [Qt WebEngine platform notes](https://doc.qt.io/qt-6.8/qtwebengine-platform-notes.html) | Linux sandboxing requires unprivileged user namespaces and seccomp-BPF. Qt documents that its setuid sandbox is disabled/unsupported. |
| Current security posture | [Qt WebEngine security advisory](https://www.qt.io/blog/security-advisory-chrome-156-webengine) | Qt advises keeping the Chromium sandbox enabled and explicitly warns against `QTWEBENGINE_DISABLE_SANDBOX` and `--no-sandbox`. |

## 3. Key findings

### 3.1 The stock Bookworm package is not yet approved

The package index reports Qt WebEngine 6.4.2. The Qt Chromium mapping page lists the 6.4.0 baseline as Chromium 102 with security patches up to Chromium 104, and 6.4.3 as Chromium 102 with security patches up to Chromium 110. The exact Bookworm binary's patch state must be verified from its Debian source package/changelog and at runtime; do not infer it solely from the upstream version string.

The project must record both values from the shipped engine:
- `qWebEngineChromiumVersion()`
- `qWebEngineChromiumSecurityPatchVersion()`

**Gate:** no public browser release may rely on an old WebEngine package unless its security support and patch provenance are demonstrably maintained for the entire release-support period.

### 3.2 A newer Qt/WebEngine stream is promising, not yet proven on Debian 12

Qt's current table lists WebEngine 6.140.1 as compatible with Qt 6.8+ and gives its Chromium security-patch version. This provides a plausible route to a newer engine without tying the browser to Bookworm's stock 6.4.2 package.

But compatibility is not established by the Qt version table alone. We still need to prove:
- the selected Qt 6.8+ runtime and WebEngine binaries can be built or deployed reproducibly on Debian 12;
- every required shared-library dependency is available at the supported Bookworm baseline or is safely bundled under the relevant licenses;
- the Chromium subprocess launches with sandboxing enabled under the actual Giri OS kernel/user-namespace policy;
- security patches can be delivered promptly without rebuilding the entire OS image;
- updates do not silently drift from the tested engine version.

Do not select Qt 6.140.1 as the production baseline until these checks pass.

### 3.3 Sandbox is a release blocker, not an optional optimization

The browser must not ship with sandboxing disabled. No build script, launcher, desktop file, environment file, test wrapper, or troubleshooting fallback may set:
- `QTWEBENGINE_DISABLE_SANDBOX=1`
- `--no-sandbox`
- `QTWEBENGINE_CHROMIUM_FLAGS=--no-sandbox`

The Debian 12 target must be checked for unprivileged user-namespace availability and seccomp-BPF. If the sandbox cannot operate under the supported Giri OS configuration, stop and resolve the OS policy or reject this engine deployment. Do not bypass the sandbox to make a demo work.

### 3.4 Qt WebEngine is an engine component, not a complete Chrome replacement

Do not promise Chrome Sync, Google Safe Browsing, Google account browser sync, or Chrome Web Store extension compatibility as built-in capabilities. These are separate product features requiring independent design, security review, and service decisions.

### 3.5 Intel HD 2000 must be treated as a legacy graphics target

The target GPU is a legacy Intel generation. No claim of hardware acceleration, WebGL support, or smooth compositing is made yet. M0 must measure both the supported graphics path and a safe software-rendering fallback. Disable WebGL by default unless a concrete feature requires it and testing establishes acceptable stability and security.

## 4. Proposed application boundary

Keep the browser's application logic independent from Qt WebEngine:

- **Application core (C++20):** tabs, navigation state, bookmarks, history, sessions, profiles, permissions, downloads, settings, and policy.
- **Engine adapter (C++20):** the only module that directly depends on Qt WebEngine APIs.
- **UI (Qt 6 Widgets):** browser chrome, tab strip, menus, dialogs, panels, and settings.
- **Persistence (SQLite):** bookmarks, history, sessions, and metadata. Define migrations and transaction boundaries before feature work.
- **Secrets:** use the desktop/system secret service when available; never store passwords, cookies, or authentication tokens as plaintext in SQLite or configuration files.
- **Network/privacy policy:** explicit permission handling, certificate errors, request policy, download destination policy, and private-profile isolation.

This boundary allows an engine replacement or version change without rewriting browser product logic.

## 5. M0 validation matrix

No test below is marked passed merely because it has been specified. Each result must include command, environment, exact package/build identifiers, logs, and outcome.

| ID | Validation | Required evidence | Current state |
|---|---|---|---|
| M0-01 | Bookworm package provenance | apt candidate, source version, Debian changelog/security tracker, runtime Chromium base + security patch versions | NOT RUN |
| M0-02 | Newer Qt/WebEngine packaging | reproducible build/deployment recipe for Qt 6.8+ plus selected WebEngine; dependency inventory | NOT RUN |
| M0-03 | Sandbox | user namespaces + seccomp-BPF confirmed; renderer subprocess sandbox observed; negative test proves no no-sandbox override | NOT RUN |
| M0-04 | X11 launch | real Giri OS X11 session, navigation, renderer restart, clean shutdown | NOT RUN |
| M0-05 | Legacy graphics | Intel HD 2000 actual-device test, software fallback test, crash/log review | NOT RUN |
| M0-06 | Resource budget | idle, 5-tab, 10-tab and media-free browsing memory/CPU measurements on 8 GB target | NOT RUN |
| M0-07 | Update operations | engine update delivered independently of full OS reinstall; rollback and failed-update behavior | NOT RUN |
| M0-08 | Licensing/SBOM | Qt/WebEngine/Chromium/third-party license inventory and redistribution obligations | NOT RUN |
| M0-09 | Product capability claims | documented exclusions for sync, Safe Browsing, extension compatibility and DRM/media features | NOT RUN |

## 6. Acceptance criteria for M0

M0 can close only when all of the following are true:

1. A specific Qt + Qt WebEngine version pair is selected with documented upstream security support and an auditable Chromium security-patch level.
2. A reproducible Debian 12-compatible packaging strategy is proven; dependency and license inventories are checked.
3. Chromium sandboxing works on the actual Giri OS security configuration without disabling it.
4. The browser launches and renders in a genuine X11 session on the target GPU or a documented supported fallback.
5. Resource measurements fit the agreed target-device budget.
6. A practical engine security-update and rollback process is demonstrated.
7. Unsupported Chrome/Google services and extension assumptions are explicitly excluded from release claims.

## 7. Current recommendation

Proceed only with a small, disposable C++20/Qt WebEngine feasibility prototype on this branch. Do not start the full browser feature implementation or declare the engine production-ready yet.

If the newer Qt/WebEngine package cannot be maintained on Debian 12 with sandboxing intact, reopen the engine decision before committing to the browser architecture.

## 8. Source links

- Debian Bookworm Qt WebEngine package: https://packages.debian.org/bookworm/libs/libqt6webenginecore6
- Debian 12 release notes, browser engines: https://www.debian.org/releases/bookworm/amd64/release-notes.en.pdf
- Qt WebEngine release cadence: https://www.qt.io/blog/new-release-cadence-for-qt-webengine-and-qt-pdf
- Qt WebEngine / Chromium version mapping: https://wiki.qt.io/QtWebEngine/ChromiumVersions
- Qt WebEngine overview and omitted Google services: https://wiki.qt.io/QtWebEngine
- Qt WebEngine Linux sandbox notes: https://doc.qt.io/qt-6.8/qtwebengine-platform-notes.html
- Qt WebEngine Chromium 156 security advisory: https://www.qt.io/blog/security-advisory-chrome-156-webengine
