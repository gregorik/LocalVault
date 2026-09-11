# Core 0.1 feature scope

Core 0.1 includes **10 of the 20 feature groups (50%)** below, based on the local
commercial LocalVault 0.4.0 implementation. This is a product-scope count:
groups are equally weighted, not a claim about lines of code, implementation
cost, or every individual control. Backup safety and integrity checks are
included throughout Core.

| # | Feature group | Core 0.1 | Commercial |
| --- | --- | --- | --- |
| 1 | Offline Fab cache discovery and local catalog | Yes | Yes |
| 2 | Text search across library metadata | Yes | Yes |
| 3 | Persistent custom tags | Yes | Yes |
| 4 | Named collections | Yes | Yes |
| 5 | Wishlist flags for tracked assets | Yes | Yes |
| 6 | Smart library filters | Five filters plus tags/collections | Expanded filters |
| 7 | Manual local backups | Latest snapshot tracked; earlier copies retained | Yes |
| 8 | Durable backup manifests | v3 manifests with file inventory | Yes |
| 9 | Checksum verification | Selected backups; SHA-1 integrity checks | Selected/all/changed backups |
| 10 | Open source and backup folders | Yes | Yes |
| 11 | Fab session reuse and owned-library sync | No | Yes |
| 12 | Remote revision/update detection | No | Yes |
| 13 | Remote thumbnails and thumbnail caching | No | Yes |
| 14 | Automatic backup of completed Fab downloads | No | Yes |
| 15 | Unreal-aware project restore and conflict preview | No | Yes |
| 16 | Backup version selection, deletion, and retention | No | Yes |
| 17 | Rebuild catalog from stored manifests | No | Yes |
| 18 | Duplicate grouping by checksum | No | Yes |
| 19 | Persistent job history and retry | No | Yes |
| 20 | Team metadata exchange and support diagnostics | No | Yes |

The commercial-only implementations are not shipped as disabled source in this
repository. Core adapts the commercial copy, checksum, manifest, atomic-write,
and cache-staging checks to its smaller offline subsystem.

Core does not acquire files from Fab, list cloud-only ownership, extract archives,
or restore Unreal packages into a project. Use the official Fab plugin to download
assets. Some Unreal asset packs install directly into project Content and never
appear in the Fab cache; project-install discovery is outside Core 0.1.

Core's wishlist marks already tracked entries; it is not a browser for unowned Fab
listings. Core tracks one latest backup per asset. Repeating a manual backup creates
a new immutable directory without deleting earlier snapshots; browsing/activating
versions and retention policies remain commercial.

Core uses its own database schema and vault root. Its v3 backup manifests retain
the commercial checksum format, but switching editions or pointing both editions
at one index is not a supported migration workflow.
