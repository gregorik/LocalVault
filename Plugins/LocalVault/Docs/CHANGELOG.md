# Changelog

## 0.2 — 2026-12-09

Major open-source refresh derived from the LocalVault 1.0 commercial architecture, remaining 100% offline and MIT-licensed.

- **1.0-inspired Slate UI & branding**: Rebuilt the browser with Unreal Editor's native `FStyleColors` palette, 23 SVG icons, the new squirrel-and-acorn plugin icon (`Icon128.png`) and keyhole-acorn header mark (`logo.svg`), clickable KPI cards, Grid and List views, sort controls, filter chips, `Ctrl+F` search focus, a live Details Drawer, and a vault free-space status bar.
- **Local folder import**: Added `ImportLocalFolder` and an **Import Folder** header button (native folder picker) so unpacked local packs (Gumroad, itch.io, studio libraries) can be cataloged, backed up, verified, and inspected alongside Fab cache entries.
- **Header-only compatibility check (UE 5.5–5.9)**: Ported read-only `.uasset`/`.umap` header inspection (`LocalVaultPackageInspector` + `LocalVaultEngineVersions`) to determine minimum Unreal Engine version, detect cooked/unversioned or too-new packages, and list referenced `/Script/` modules without loading UObjects.
- **Catalog management**: Added `RemoveTrackedAsset` (removes index entry only; never deletes disk files), recorded local/backup byte sizes and backup timestamps, and upgraded catalog schema to `LocalVaultCore.v2` while remaining backward-compatible with `LocalVaultCore.v1` and legacy OSS indexes.
- **Unreal Engine 5.9 support**: Expanded supported targets and validation scripts to UE 5.5, 5.6, 5.7, 5.8, and 5.9 (Win64).
- **Expanded automation suite**: Added 4 new tests (10/10 total under `LocalVault.Core.*`) covering local folder ID determinism, package header/cooked/too-new inspection, engine version table parity, and payload compatibility checks.

### Compatibility and limits

- Windows (Win64) only; Unreal Engine 5.5–5.9.
- 100% offline: no Fab/EOS account session, cloud ownership sync, auto-backup watcher, project restore, 22-rule safety scanner/quarantine, sandboxed trials, CI audit commandlet, or MCP bridge ship in Core 0.2.
- Verification checks byte integrity against `LocalVaultManifest.json` at check time; verified badges reset on editor restart.

---

## 0.1 — 2026-09-11

First versioned OSS release, based on the public Core browser and a curated half of the local commercial 0.4.0 feature groups.

- Add collections, wishlist, exact tag/collection filters, and storage-state filters.
- Add background manual backups, v3 manifests, SHA-1 verification, and folder access.
- Preserve previous backups; reject overlapping paths, linked folders, incomplete downloads, and mismatched manifest identities.
- Add durable atomic catalog saves and import of the previous OSS index.
- Remove the mandatory Fab dependency and misleading cloud-sync/download claims.
- Fix browser delegate lifetime and preserve selection across catalog refreshes.
- Add MIT licensing, explicit 10/20 scope, packaging checks, and six Unreal tests.
