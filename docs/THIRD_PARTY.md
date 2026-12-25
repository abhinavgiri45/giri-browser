# Third-party components and SBOM status

The build directly uses Qt 6 Widgets, Qt WebEngine (including its Chromium-derived engine), and SQLite. Debian 12 CI resolved Qt and Qt WebEngine to version 6.4.2 packages and SQLite to Debian's system library. The Debian package's generated shared-library dependencies are derived with `dpkg-shlibdeps`.

This list is not a complete machine-readable SBOM. Transitive package versions, source revisions, license texts, and Chromium security patch revision have not been captured into an SPDX or CycloneDX document. Consult the Debian package metadata and source packages for their authoritative licensing and patch records before redistribution. The repository currently has no project license, and the supplied artwork has no identified license; see `packaging/copyright`. These gaps block a distributable release.
