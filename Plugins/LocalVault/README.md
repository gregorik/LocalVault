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

See the [Core vs. Commercial 1.0 feature matrix](Docs/FEATURES.md) for the exact scope split.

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

## 🚀 Installation

1. Put the `LocalVault` folder in `YourProject/Plugins/LocalVault`.
2. Restart Unreal Editor and enable **LocalVault Core**. Source installs require a C++ host project and the engine's supported Visual Studio C++ toolchain.
3. Open **Window > LocalVault Core**.
4. Open **Project Settings > Plugins > LocalVault Core** (or click the gear icon in the header) to choose a dedicated vault storage directory. Restart after changing it. The default is `../LocalVaultCoreStorage`, relative to the project directory.

Windows (Win64) / Unreal Engine **5.5, 5.6, 5.7, 5.8, and 5.9** are supported. Install only one edition (Core or Commercial) per project and use separate vault roots.

## 📖 Documentation

- [Core vs. Commercial 1.0 Feature Matrix](Docs/FEATURES.md)
- [Changelog](Docs/CHANGELOG.md)
- [Validation Report](Docs/VALIDATION.md)
- [Quick Start HTML](Docs/index.html)

## 🙋‍♂️ License and support

[MIT](LICENSE), copyright GregOrigin (Andras Gregori). Report issues on [GitHub](https://github.com/gregorik/LocalVault/issues).
