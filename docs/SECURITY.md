# Security status and reporting

Security defects should be reported privately through GitHub Security Advisories for `abhinavgiri45/giri-browser` when private reporting is enabled. If it is unavailable, contact the repository maintainer before publishing exploit details.

The application delegates page rendering and TLS handling to Qt WebEngine. It blocks top-level navigation to non-HTTP(S) schemes except `about:blank`, disables JavaScript pop-up windows and local-content file/remote access, and prompts on supported camera, microphone, location, notification, screen-capture and mouse-lock requests with the requesting origin shown. Permission choices are allow-once or deny; they are not persisted. Downloads require a user-selected destination.

The application does not override certificate failures. It relies on Qt WebEngine's default certificate behavior, which has not been independently tested. Chromium sandbox operation, renderer isolation, certificate-error UX, private-profile teardown, permission UI and download safety remain unverified. Never disable the Chromium sandbox or use a `--no-sandbox` workaround to make a release build run.

The Debian 12 CI environment has resolved Qt/Qt WebEngine to 6.4.2 packages. The exact Chromium source revision and Debian backport set must be recorded and reviewed for the actual shipped runtime. Qt's 2026 security advisories discuss later Qt WebEngine version ranges and explicitly describe status before Qt 6.8.0 as unknown; this project therefore does not infer that the older Bookworm package is either vulnerable or safe. A successful compile is not a security audit.

No password manager, credential storage, extension runtime or built-in malware scanning exists. Release remains blocked pending engine patch-provenance review, sandbox verification, TLS tests, runtime integration tests, target desktop validation, project/artwork licensing and a complete SBOM.