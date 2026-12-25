# Threat model (current MVP)

## Assets

- Browser history and bookmarks in the user's application data directory.
- Persistent cookies, cache, and site storage managed by Qt WebEngine.
- Files selected by the user as download destinations.

## Relevant threats

- Malicious websites and hostile web content exploiting the rendering engine.
- Phishing or deceptive pages requesting the user to trust content.
- Unexpected downloads or unsafe user-selected destinations.
- Local users or malware with access to the same account reading profile data.
- Unpatched Chromium vulnerabilities in the shipped Qt WebEngine runtime.

## Current controls and gaps

Rendering is delegated to Qt WebEngine and its OS package; the project has not verified sandbox operation. The UI prompts for supported WebEngine permissions with the origin shown and an allow-once/deny choice; this interaction has not been tested in a running desktop browser. Downloads require a destination choice and are not launched by the application. SQLite values use prepared statements. History removes user info, fragments, and several common secret-like query keys, but that filter is not comprehensive. History and profile data are persistent and are not encrypted by this application. There is no private mode, persistent permission manager, site-data clearing UI, download scanning, credential manager, extension runtime, sync service, or tested recovery process.

This threat model is incomplete until the engine build, sandbox, certificate handling, permission paths, and target desktop are tested. It does not establish that the product is safe for high-risk use.
