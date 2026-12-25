# Security status and reporting

Security defects should be reported privately through GitHub Security Advisories for `abhinavgiri45/giri-browser` when private reporting is enabled. If it is unavailable, contact the repository maintainer before publishing exploit details.

The application delegates page rendering and TLS handling to the Qt WebEngine package supplied by the OS. The current build does not independently verify Chromium sandbox operation, certificate failure UX, permission decisions, origin isolation, download safety, or patch freshness. Do not disable the Chromium sandbox to work around launch failures. No password manager or credential storage exists.

The packaged CI build uses Debian Bookworm Qt WebEngine `6.4.2-final+dfsg-1`; its Chromium base/security patch provenance and ongoing support have not been established by this project. A successful compilation is not a security audit. Release remains blocked pending engine maintenance review and runtime security evidence.
