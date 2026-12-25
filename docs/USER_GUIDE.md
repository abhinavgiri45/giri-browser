# User guide

Launch **Giri Browser** from the desktop application menu or run `giri-browser`.

## Browsing

Enter an HTTP/HTTPS address or a search phrase in the address bar. Choose DuckDuckGo or Google in the search-provider selector. The navigation bar provides Back, Forward, Reload, Stop and Home. Open tabs with **+** or Ctrl+T; drag tabs to reorder them. Close a tab with its close control or Ctrl+W.

## Bookmarks and history

Use the star button to bookmark the current page. The Bookmarks menu opens saved entries; double-click an entry to navigate and use Remove bookmark to delete it. The History menu lists visited pages and provides a clear-history control. History URLs are redacted on a best-effort basis before storage.

## Downloads and settings

When a download starts, choose its destination. Existing files require a separate replacement confirmation. The browser reports progress and completion/failure in the status bar. Settings lets you choose the default search provider, an HTTP/HTTPS homepage and an existing download directory.

## Private tabs

Use the private-tab button or Ctrl+Shift+N. A private tab uses its own off-the-record WebEngine profile; its browsing visits are not added to the local history or bookmarks. Closing the private tab discards its temporary profile. A file you explicitly download remains on disk. Private browsing is not anonymity: websites, network providers, DNS resolvers and the operating system may still observe activity.

## Session recovery

Giri Browser saves a local snapshot of up to 20 ordinary HTTP/HTTPS tabs and restores them at the next launch. Private tabs are never included. Session URLs are passed through the same best-effort redaction used for history, so some query parameters may not be restored.

## Keyboard shortcuts

- Ctrl+L: focus/select address bar
- Ctrl+T: new tab
- Ctrl+Shift+N: new private tab
- Ctrl+W: close tab
- Ctrl+Tab / Ctrl+Shift+Tab: next/previous tab
- Ctrl+R: reload
- Alt+Left / Alt+Right: back/forward
- Ctrl+F: find in page
- Ctrl+Plus / Ctrl+Minus: zoom in/out
- Ctrl+0: reset zoom

## Data clearing and limitations

History → Clear cookies, cache and history requests deletion of profile cookies, HTTP cache, visited-link state and local history. It is not a complete site-data or forensic wipe. It does not promise to remove every site's local storage, IndexedDB, service-worker data, downloaded files, DNS/network caches or backups.

This is a development build, not a hardened browser for sensitive browsing. The Chromium sandbox, certificate-error behavior, permission prompts, download flow, private-profile isolation and target desktop session still require runtime testing. See [release status](RELEASE_STATUS.md).