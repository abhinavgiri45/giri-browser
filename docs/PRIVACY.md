# Privacy behavior

The MVP contains no telemetry or Giri-hosted search service. When a user searches, the selected external provider receives the query. Opening websites sends normal network requests to those sites.

Visited HTTP(S) page URLs and titles are written to local SQLite history after successful loads. History removes user information, fragments, common credential-named query items and the search query on Google/DuckDuckGo result URLs. This is a best-effort filter; it cannot identify every possible secret. Bookmarks are stored in the same database.

Giri Browser saves a local session snapshot of up to 20 ordinary HTTP/HTTPS tabs in application settings so those tabs can be restored at the next launch. Session URLs pass through the history URL redaction function. Private tabs are excluded from session recovery. Redaction is not a guarantee that every sensitive URL component is removed.

Cookies, cache and other WebEngine storage use a persistent profile under the Qt application data directory. The clear-browsing-data control requests deletion of profile cookies, HTTP cache, visited-link state and the local history table; bookmarks and browser settings are retained. It is not a complete site-data wipe: it does not claim to remove every origin's local storage, IndexedDB, service-worker data, downloaded files, DNS/network caches, backups or forensic traces.

Private tabs use a separate unnamed off-the-record Qt WebEngine profile per private tab. Cookies and web storage are memory-only, and private visits are not added to local history, bookmarks or the saved session. The temporary profile is discarded when its page is destroyed. Downloads intentionally remain on disk if the user saves them. Private mode does not make the user anonymous: websites, network providers, DNS resolvers and the operating system may still observe activity.

No password manager or credential storage is implemented. This document describes intended application behavior; private-profile isolation and clearing behavior still require genuine runtime integration tests. It is not a promise of forensic erasure or complete privacy.