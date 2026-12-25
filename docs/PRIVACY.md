# Privacy behavior

The MVP contains no telemetry or Giri-hosted search service. When the user searches, the selected external provider receives the query. Opening websites sends normal network requests to those sites. The selected provider is not changed automatically by the address parser.

Visited HTTP(S) page URLs and titles are written to the local SQLite history database after successful loads. History removes user information, fragments, and query items with common credential names such as token, code, password, session, and key. This is a best-effort filter and does not identify every possible secret. Bookmarks are stored in the same database. Cookies, cache, and other WebEngine storage use a persistent profile under the Qt application data directory. There is no private-browsing mode or UI for clearing all site data yet. A user can remove the application data directory after closing the browser, but this is not an in-app privacy control and does not guarantee forensic erasure from storage media or backups.

This document describes the current MVP. It is not a promise that the browser prevents sites, network providers, or the operating system from observing activity.
