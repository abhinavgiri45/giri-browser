# Threat model

## Assets

- Browser history, bookmarks and saved session URLs in the user's application data directory.
- Persistent cookies, cache and site storage managed by Qt WebEngine.
- Files explicitly selected by the user as download destinations.

## Relevant threats

- Malicious websites and hostile web content exploiting the rendering engine.
- Phishing or deceptive pages requesting permissions.
- Unexpected downloads or unsafe user-selected destinations.
- Local users or malware with access to the same account reading profile/session data.
- Unpatched Chromium vulnerabilities in the shipped Qt WebEngine runtime.
- Sensitive URL components surviving best-effort history/session redaction.

## Current controls and gaps

Rendering is delegated to Qt WebEngine and its OS package; the project has not verified sandbox operation. The UI prompts for supported WebEngine permissions with the origin shown and an allow-once/deny choice; this interaction has not been tested in a running desktop browser. Downloads require a destination choice and are not automatically launched. SQLite values use prepared statements.

History and session URLs remove user information, fragments and several common secret-like query keys, but the filter is not comprehensive. Session recovery stores up to 20 ordinary tabs; private tabs are excluded. Profile data and session settings are not encrypted by this application. Private tabs use off-the-record profiles, but isolation and profile teardown need runtime tests. Clearing data is not a complete site-data wipe.

There is no password manager, persistent permission manager, extension runtime, sync service, download scanner, or verified recovery process. The shipped engine patch set, TLS behavior, sandbox, permission paths and target desktop must be tested before release. This threat model does not establish that the product is safe for high-risk use.