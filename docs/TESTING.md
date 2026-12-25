# Testing evidence

## Confirmed automated CI

GitHub Actions run [Native build #44](https://github.com/abhinavgiri45/giri-browser/actions/runs/51760596716) passed on Debian 12. The job configured CMake, built the application and test executable, passed CTest, created the amd64 Debian package, installed it, checked the executable/desktop entry/icon paths, removed it and reinstalled it.

The current QtTest suite covers search/address parsing, history URL redaction, bookmark/history lifecycle and persistence, SQLite open failure, download filename collisions and settings persistence. These are logic/database tests, not browser-engine integration tests.

## Runtime checks not yet established

- Launching the browser in a genuine X11/desktop session and navigating real websites.
- Download completion, interrupted-download handling and file replacement behavior.
- TLS invalid-certificate handling and certificate-error UX.
- Chromium sandbox status and renderer process isolation.
- Private-profile cookie/storage isolation and profile teardown.
- Interactive permission prompts and actual permission enforcement.
- Session recovery after normal close and simulated crash.
- Clean runtime-only Debian 12 installation, desktop menu/taskbar rendering and Intel HD 2000 behavior.
- Startup, memory, multi-tab and navigation benchmarks.

Commits after run #44 add session recovery and browser shortcuts. Their CI runs must pass before those changes are treated as build-verified. A green container build is not proof of a working graphical browser or a security audit.