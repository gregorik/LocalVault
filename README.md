<div align="center">
  <img src="Docs/localvault-logo.png" alt="LocalVault Logo" width="160" />

  <h1>LocalVault Core 0.2</h1>
  <p><b>Squirrel away your local Unreal Engine assets — offline, checksum-verified, and MIT-licensed.</b></p>

  <p>
    <img src="https://img.shields.io/badge/Unreal_Engine-5.5–5.9-blue.svg?logo=unrealengine&logoColor=white" alt="Unreal Engine 5.5–5.9" />
    <img src="https://img.shields.io/badge/License-MIT-green.svg" alt="License: MIT" />
    <img src="https://img.shields.io/badge/Platform-Windows_(Win64)-lightgrey.svg" alt="Platform: Windows" />
    <img src="https://img.shields.io/badge/Edition-Core_0.2_(Open_Source)-orange.svg" alt="Core 0.2" />
  </p>
</div>

---

**LocalVault Core 0.2** is the stripped-down, open-source sibling of the commercial **LocalVault 1.0** Unreal Engine plugin. It runs 100% offline inside the Unreal Editor (UE 5.5–5.9 on Windows), never asks for your Epic credentials, and makes zero network requests.

Scan your local Fab cache or import any unpacked asset folder (Gumroad, itch.io, KitBash3D, studio packs), organize with tags, collections, and wishlist flags, take immutable SHA-1 checksum-verified backups with v3 manifests, and inspect `.uasset`/`.umap` headers for UE 5.5–5.9 engine compatibility **without loading UObjects**.

See the [Core vs. Commercial 1.0 feature matrix](Plugins/LocalVault/Docs/FEATURES.md) for the exact scope split.

<div align="center">
  <a href="https://www.youtube.com/watch?v=pO7-f5DUGp4">
    <img src="https://img.youtube.com/vi/pO7-f5DUGp4/maxresdefault.jpg" alt="LocalVault: Take control of your Fab library — watch on YouTube" width="720" />
  </a>
  <p><sub>▶ <a href="https://www.youtube.com/watch?v=pO7-f5DUGp4">Watch the LocalVault overview on YouTube</a> (shows the full commercial 1.0 workflow; Core 0.2 scope is listed below)</sub></p>
</div>

## ✨ What's new in 0.2

- **1.0-inspired Editor UI & new logo** — Rebuilt Slate browser using Unreal Editor's native `FStyleColors` palette, crisp SVG icons, clickable KPI cards, Grid and List views, sort controls, filter chips, a live Details Drawer, and the new squirrel-and-acorn identity.
- **Local folder import** — Register any local unpacked asset pack directory alongside your Fab cache payloads, and back it up or inspect it with the same workflow.
- **Header-only compatibility check (UE 5.5–5.9)** — Read `.uasset` and `.umap` headers directly on disk without loading UObjects to find the minimum Unreal Engine version, detect cooked/unversioned or too-new packages, and list referenced `/Script/<Module>` dependencies.
- **Unreal Engine 5.9 support** — Validated across UE 5.5, 5.6, 5.7, 5.8, and 5.9 on Win64.
- **Seamless upgrade from 0.1** — Reads Core 0.1 (`LocalVaultCore.v1`) and legacy `Saved/LocalVault/Database.json` indexes automatically.

## ⚖️ Core 0.2 vs. Commercial 1.0

| Area | LocalVault Core 0.2 (MIT) | LocalVault 1.0 (Commercial) |
| --- | --- | --- |
| **Offline Fab cache & local folder catalog** | Yes | Yes + Epic Launcher `VaultCache` & `.zip` ingest |
| **Search, tags, collections, wishlist, grid/list UI** | Yes | Yes + thumbnails, duplicates, multi-tab drawer |
| **Manual backups, v3 manifests & SHA-1 verify** | Latest snapshot tracked; earlier copies kept | Multi-version history, retention, verify changed/all, rebuild index |
| **Engine compatibility check (UE 5.5–5.9)** | Header-only min engine, cooked/too-new & `/Script/` list | Full module/plugin matrix, listing-claim audit, one-click plugin enable, HTML reports |
| **Fab/EOS session reuse & owned-library sync** | No (100% offline) | Yes (remote revision update detection & thumbnails) |
| **Auto-backup watcher** | No | Yes (watches Fab cache & project installs) |
| **Original-path & World Partition restore** | No | Yes (preview, clash guard, OFPA external actors) |
| **22-rule safety firewall & quarantine** | No | Yes (startup Python, `.blend` scripts, disguised EXEs, build steps, MCP write tools, Defender, SHA-1 trust, HTML reports) |
| **Sandboxed headless trials & refund evidence** | No | Yes (separate editor process + evidence report) |
| **Studio CI audit & AI/MCP scripting facade** | No | Yes (`-run=LocalVaultAudit`, JSON library, UE 5.8/5.9 MCP bridge) |

Commercial-only features are not shipped as disabled code in this repository; Core 0.2 has zero `HTTP`, `EOSSDK`, `EOSShared`, or `Fab` module dependencies.

### 🎬 Earlier LocalVault demos

- [Watch the original v0.1 demo](https://www.youtube.com/watch?v=Yl1r3YHAncg)
- [Watch the original v0.2 demo](https://www.youtube.com/watch?v=s9BQGs9g1SE)

## 🚀 Installation

1. Clone this repository (or download a release archive from [Releases](https://github.com/gregorik/LocalVault/releases)).
2. Copy `Plugins/LocalVault` into `YourProject/Plugins/LocalVault`.
3. Restart Unreal Editor and enable **LocalVault Core**. Source installs require a C++ host project and the engine's supported Visual Studio C++ toolchain.
4. Open **Window > LocalVault Core**.
5. Click the **Settings** gear (or open **Project Settings > Plugins > LocalVault Core**) to choose a dedicated vault storage directory. Restart after changing it. The default is `../LocalVaultCoreStorage`, relative to the project directory.

Windows (Win64) / Unreal Engine **5.5, 5.6, 5.7, 5.8, and 5.9** are the supported targets. Mac and Linux are not validated in 0.2.

> **Important:** Core and Commercial LocalVault share the `LocalVault` module name. Install only one edition per project and keep their vault storage roots separate.

## 📖 Use

- **Scan Cache**: Download assets with the official Fab plugin, then click **Scan Cache**. If Fab is not loaded, Core checks the configured **Fab Cache Path** or falls back to the temporary `FabLibrary` directory. Incomplete downloads and BuildPatch staging folders are skipped automatically.
- **Import Folder**: Click **Import Folder** to register any local unpacked asset pack directory (Gumroad, itch.io, contractor deliveries, etc.). Imported folders stay tracked across Fab cache scans.
- **Organize**: Filter by status from the left rail or KPI cards, combine with search (`Ctrl+F`) and Collection/Tag filters, sort by Title, Size, Engine, or Status, and switch between Grid and List views. Edit tags, collections, and wishlist flags directly in the Details Drawer (supports single and multi-select).
- **Back Up & Verify**: Select one or more assets and click **Back Up** to copy payloads into immutable snapshot directories alongside a `LocalVaultManifest.json` (v3) file inventory. Click **Verify** later to re-hash the stored copy against its manifest — even if the original source folder is gone. Use **Cancel** in the status bar to stop between files.
- **Check Compat**: Click **Check Compat** to inspect every `.uasset` and `.umap` header on disk without loading UObjects. Core reports the minimum Unreal Engine version (5.5–5.9), flags cooked/unversioned or too-new packages, and lists referenced `/Script/` modules.

Each backup writes to a new GUID-named directory and never overwrites previous snapshots. Core tracks the latest successful backup only and never deletes user files (removing an item only removes its catalog record). Verification checks byte integrity at check time; the verified badge resets on editor restart so stale checks are never shown as current.

## 🛠️ Architecture flow

```mermaid
graph LR
    A["Fab Cache / Local Folders"] -->|"Offline scan or folder import"| B["LocalVault Core 0.2"]
    B -->|"Read-only header scan"| C["UE 5.5–5.9 Compat Check"]
    B -->|"Manual copy & SHA-1 verify"| D[("Immutable Vault + v3 Manifests")]

    style A fill:#152033,stroke:#3B82F6,stroke-width:2px,color:#fff
    style B fill:#1E3A5F,stroke:#00E5FF,stroke-width:2px,color:#fff
    style C fill:#111A27,stroke:#10B981,stroke-width:2px,color:#fff
    style D fill:#1E3A5F,stroke:#F59E0B,stroke-width:2px,color:#fff
```

## 📦 Persistence and upgrade

The catalog lives in `<vault>/.LocalVaultCore/Database.json` (`LocalVaultCore.v2`) with atomic writes and a `.bak` backup of the previous index.

- **Upgrading from Core 0.1**: Existing `LocalVaultCore.v1` indexes load automatically and upgrade on the next save.
- **Upgrading from legacy OSS**: If no Core index exists, an old `Saved/LocalVault/Database.json` is imported read-only without modifying the original file.
- **Corruption safety**: Malformed or unsupported indexes disable writes rather than overwriting your catalog with an empty file.

Use one editor instance per Core vault. Linked/junction directories and incomplete `.partial`/`.tmp` payloads are rejected for safety.

## 🧪 Build and test

On Windows with PowerShell 7 and a supported Unreal Engine installation (5.5–5.9):

```powershell
pwsh ./Scripts/Check-Release.ps1
pwsh ./Scripts/Test-LocalVault.ps1 -UnrealRoot 'C:/Program Files/Epic Games/UE_5.9'
```

`Test-LocalVault.ps1` builds an isolated plugin package with `RunUAT BuildPlugin` and runs **10 editor automation tests** (`LocalVault.Core.*`) using temporary directories, without touching your real Fab cache. See [validation results](Plugins/LocalVault/Docs/VALIDATION.md) and [release notes](Plugins/LocalVault/Docs/CHANGELOG.md) for details.

## 🙋‍♂️ License and support

[MIT](LICENSE), copyright GregOrigin (Andras Gregori). This license covers the plugin source, icons, and documentation, not Unreal Engine or any user's third-party assets.

- Report issues on [GitHub](https://github.com/gregorik/LocalVault/issues).
- For the full **LocalVault 1.0** commercial edition, documentation, or studio consulting, visit [gregorigin.com](https://gregorigin.com) or join the [GregOrigin Discord](https://discord.gg/nqYQ5mtmHb).

---

<div align="center">
  <b>Built by Andras Gregori at <a href="https://gregorigin.com">GregOrigin</a></b><br>
  <i>"Building tools that empower creators to shape worlds."</i>
</div>
