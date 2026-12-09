# LocalVault Core 0.2 vs. Commercial 1.0 Feature Scope

LocalVault Core 0.2 is an offline, MIT-licensed open edition derived from the **LocalVault 1.0** commercial plugin. It provides a genuinely usable local vault, organizer, and header-only engine compatibility inspector while keeping network sync, automated protection, project restore, safety scanning, sandboxed trials, and studio automation in the commercial 1.0 edition.

| # | Feature group | Core 0.2 (MIT) | Commercial 1.0 |
| --- | --- | --- | --- |
| 1 | Offline Fab cache discovery & local catalog | Yes | Yes |
| 2 | Local unpacked folder import | Yes | Yes (+ `.zip` extraction & Epic Launcher `VaultCache`) |
| 3 | Full-text search across catalog metadata | Yes | Yes |
| 4 | Persistent custom tags | Yes | Yes |
| 5 | Named collections | Yes | Yes |
| 6 | Local wishlist flags | Yes | Yes |
| 7 | Modern editor-themed Slate UI (KPIs, Grid/List, Drawer) | Yes | Expanded (6-tab drawer, thumbnails, Review/Quarantine/Jobs views) |
| 8 | Smart status & metadata filters | 7 status filters + tags/collections | 19 smart filters + listing type & engine chips |
| 9 | Manual local backups (immutable snapshots) | Latest snapshot tracked; earlier copies retained | Multi-version history, activation, deletion & retention |
| 10 | Durable v3 backup manifests & SHA-1 verification | Selected backups (`Verify`) | Selected, changed-only (`Verify Changed`) & all (`Verify All`) |
| 11 | Direct folder access (vault, source, backup) | Yes | Yes |
| 12 | Header-only UE 5.5–5.9 package compatibility inspection | Min engine, cooked/too-new detection & `/Script/` list | Full module/plugin matrix, descriptor/binary audit, listing-claim check, one-click plugin enable & HTML reports |
| 13 | Fab/EOS session reuse & owned-library sync | No | Yes |
| 14 | Remote revision/update detection & thumbnails | No | Yes |
| 15 | Automatic background backup of Fab downloads & installs | No | Yes |
| 16 | Original-path project restore & World Partition (`OFPA`) | No | Yes (preview, clash guard, never overwrites) |
| 17 | Rebuild catalog from stored manifests & checksum duplicates | No | Yes |
| 18 | 22-rule safety firewall, quarantine & Microsoft Defender | No | Yes (startup Python, `.blend` scripts, disguised EXEs, build steps, MCP write tools, SHA-1 trust, HTML reports) |
| 19 | Headless sandboxed trials & refund evidence report | No | Yes |
| 20 | Studio CI audit commandlet, AI/MCP facade, Jobs, Team metadata & Price Watch | No | Yes |

## Strict Open-Source Boundaries

- Commercial-only subsystems are **not** shipped as disabled or gated source in this repository.
- Core 0.2 has zero `HTTP`, `EOSSDK`, `EOSShared`, `Fab`, or `LocalVaultTrialRunner` module dependencies and makes zero network requests.
- Core 0.2 never extracts archives, modifies project `Content/`, or deletes user files on disk (`Remove` only drops the catalog record).
- Core 0.2 uses its own database root (`<vault>/.LocalVaultCore/Database.json`, schema `LocalVaultCore.v2`) and upgrades Core 0.1 (`LocalVaultCore.v1`) and legacy OSS indexes automatically. Keep Core and Commercial vaults separate.
