# 🛡️ LocalVault Core 0.1

![Unreal Engine](https://img.shields.io/badge/Unreal_Engine-5.5–5.8-blue.svg?logo=unrealengine&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-green.svg)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey.svg)

An MIT-licensed, offline Fab cache organizer for Unreal Engine, with manual,
checksum-verified backups. Core includes 10 of 20 commercial feature groups;
see the [feature matrix](Plugins/LocalVault/Docs/FEATURES.md) for the exact split.

Search your local catalog, manage tags and collections, mark wishlist entries,
filter by storage state, back up selected payloads, verify their contents, and
open their folders directly from the editor. Core never requests your Epic
credentials and makes no network requests.

### 🎬 Earlier LocalVault demos

[Watch the original v0.1 demo](https://www.youtube.com/watch?v=Yl1r3YHAncg) ·
[Watch the original v0.2 demo](https://www.youtube.com/watch?v=s9BQGs9g1SE)

[![LocalVault demo — watch on YouTube](https://img.youtube.com/vi/Yl1r3YHAncg/maxresdefault.jpg)](https://www.youtube.com/watch?v=Yl1r3YHAncg)

These videos show earlier LocalVault versions; the Core 0.1 feature scope and
controls are documented below.

## 🚀 Installation

1. Download a matching Windows package from [Releases](https://github.com/gregorik/LocalVault/releases/tag/v0.1), or clone this repository.
2. Put the package's `LocalVault` folder (or the repository's `Plugins/LocalVault` folder) in `YourProject/Plugins/`.
3. Restart the editor and enable LocalVault Core. For source installs, use a C++ host project and the engine's supported Visual Studio C++ toolchain; Blueprint-only projects should use the matching prebuilt package.
4. Open **Window > LocalVault**.
5. In **Project Settings > Plugins > LocalVault Core**, choose a dedicated storage path. Restart after changing it. The default is `../LocalVaultCoreStorage`, relative to the project directory.

Windows / Unreal Engine 5.5, 5.6, 5.7, and 5.8 are the release targets.
Prebuilt packages use 5.5.4, 5.6.1, 5.7.4, and 5.8.2 respectively; other patch
versions or custom engine builds may require compilation from source.
Mac and Linux are not validated or included in 0.1.

Core and commercial LocalVault use the same module name. Install only one edition
in a project. Use separate storage roots; do not point Core at a commercial vault.

## 📖 Use

Download assets through the official Fab plugin, then click **Scan local cache**.
If Fab is not loaded, Core uses the temporary `FabLibrary` folder; set **Fab Cache
Path** when your cache lives elsewhere. Offline cache entries may have asset IDs
as titles because account metadata is unavailable. Assets installed straight into
project Content by Fab are not discovered by this cache-only edition.

Select one or more rows to add/remove tags or collection membership, set wishlist
flags, or run **Back up selected**. Search and the sidebar filters combine.
**Verify selected** reads the backup and compares it with its manifest, even if the
original cache has been deleted. **Cancel** stops work between files; a large
single-file copy or checksum pass may take time to finish.

Each backup gets a unique directory containing a payload and
`LocalVaultManifest.json`. New backups never overwrite previous snapshots.
Core tracks the latest successful snapshot only. Previous copies and incomplete
failed copies remain on disk for inspection; there is no automatic pruning.
Archives are stored as opaque files, not extracted or injected into a project.

Verification means that bytes matched at check time. It is an integrity check, not
proof of publisher authenticity. The verified badge resets when the editor
restarts. Use **Verify selected** again after external edits.

## 🛠️ Architecture flow

```mermaid
graph LR
    A["Fab"] -->|"Official Fab download"| B["Unreal Editor"]
    B -->|"Cached payloads"| C["Local Fab cache"]
    C -->|"Offline scan"| D["LocalVault Core"]
    D -->|"Manual copy and checksum verification"| E[("Local vault")]

    style A fill:#152033,stroke:#3B82F6,stroke-width:2px,color:#fff
    style B fill:#111A27,stroke:#3B82F6,stroke-width:2px,color:#fff
    style C fill:#111A27,stroke:#64748B,stroke-width:2px,color:#f59e0b
    style D fill:#1E3A5F,stroke:#00E5FF,stroke-width:2px,color:#fff
    style E fill:#1E3A5F,stroke:#00E5FF,stroke-width:2px,color:#fff
```

## 📦 Persistence and upgrade

The catalog lives in `<vault>/.LocalVaultCore/Database.json`. Writes preserve the
previous index as `Database.json.bak`. On the first run, an existing
`Saved/LocalVault/Database.json` from the old OSS version is imported without
changing that file. Malformed or unsupported indexes block writes instead of
being replaced with an empty catalog. To recover, close the editor, preserve the
damaged file, and restore a known-good index.

Use one editor instance per Core vault. Linked/junction payloads and incomplete
Fab staging downloads are excluded. Network collaboration, account sync,
automatic backups, project restore, and version management remain commercial.
See the [full scope](Plugins/LocalVault/Docs/FEATURES.md).

## 🧪 Build and test

On Windows with PowerShell 7 and a supported engine installation:

```powershell
pwsh ./Scripts/Test-LocalVault.ps1 -UnrealRoot 'F:/Epic Games/UE_5.5'
```

The script builds an isolated plugin package and runs six editor automation tests
using temporary data, without scanning your Fab cache. Repeat for each engine.
The GitHub workflow checks release metadata and source boundaries; Unreal
compilation requires a local licensed engine installation.

See [release notes](Plugins/LocalVault/Docs/CHANGELOG.md) for validation details
and known limitations. Interactive editor and live Fab-download behavior still
require a manual smoke test.

## 🙋‍♂️ License and support

[MIT](LICENSE), copyright GregOrigin / Andras Gregori. This license covers the
plugin source and documentation, not Unreal Engine or any user's Fab assets.

Report issues on [GitHub](https://github.com/gregorik/LocalVault/issues).
For consulting and custom pipeline integration, [contact GregOrigin](https://gregorigin.com).

---

<div align="center">
  <b>Built by Andras Gregori at <a href="https://gregorigin.com">GregOrigin</a></b><br>
  <i>"Building tools that empower creators to shape worlds."</i>
</div>
