# Changelog

## 0.1 — 2026-09-11

First versioned OSS release, based on the public Core browser and a curated half
of the local commercial 0.4.0 feature groups.

- Add collections, wishlist, exact tag/collection filters, and storage-state filters.
- Add background manual backups, v3 manifests, SHA-1 verification, and folder access.
- Preserve previous backups; reject overlapping paths, linked folders, incomplete
  downloads, and mismatched manifest identities.
- Add durable atomic catalog saves and import of the previous OSS index.
- Remove the mandatory Fab dependency and misleading cloud-sync/download claims.
- Fix browser delegate lifetime and preserve selection across catalog refreshes.
- Add MIT licensing, explicit 10/20 scope, packaging checks, and six Unreal tests.

### Compatibility and limits

Built successfully and passed 6/6 editor automation tests on each of UE 5.5.4,
5.6.1, 5.7.4, and 5.8.2. See [validation details](VALIDATION.md).

Windows only; engine targets 5.5–5.8. Engine-specific binary packages must match
the editor version. The source package requires a C++ toolchain.

Core scans the local Fab cache, not cloud ownership or project-installed packs.
No Fab downloads, account session, auto-backup watcher, restore, version manager,
team exchange, or remote thumbnail code ships in Core.

Checksums compare byte integrity, not asset authenticity. Backups are immutable
snapshots, with only the latest tracked in the catalog. Incomplete and older copies
are retained on disk. Cancellation is checked between files; copies/checksums of
very large files can delay cancellation and editor shutdown.

Use one editor per vault and separate Core/commercial storage. Interactive Slate
UI and live Fab-download integration have not been manually validated for this
release; automation exercises temporary payloads and indexes.
