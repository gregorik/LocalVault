# Release 0.2 validation

Verified on Windows (Win64) on 2026-12-09 against the final release source.

| Engine installation | BuildPlugin / Win64 editor binary | Automation |
| --- | --- | --- |
| 5.5.4, changelist 40574608 | Pass (0 LocalVault warnings) | 10/10; 0 failures, 0 skipped |
| 5.6.1, changelist 44394996 | Pass (0 LocalVault warnings) | 10/10; 0 failures, 0 skipped |
| 5.7.4, changelist 51494982 | Pass (0 LocalVault warnings) | 10/10; 0 failures, 0 skipped |
| 5.8.4, changelist 58902052 | Pass (0 LocalVault warnings) | 10/10; 0 failures, 0 skipped |
| 5.9.0, changelist 60738873 | Pass (0 LocalVault warnings) | 10/10; 0 failures, 0 skipped |

The ten `LocalVault.Core.*` tests cover:
1. Directory backup, v3 manifests, and verification after source removal (`BackupAndManifestRoundTrip`)
2. Single-file tampering, missing payload, and wrong-asset manifest rejection (`DetectsTamperingAndWrongManifest`)
3. Repeated backup snapshot preservation and safe cancellation (`RepeatedBackupPreservesPreviousBytes`)
4. Overlapping and missing source path rejection (`RejectsOverlappingAndMissingSources`)
5. Legacy OSS, Core 0.1 (`v1`), and Core 0.2 (`v2`) catalog decoding and corruption rejection (`DatabaseMigrationAndCorruption`)
6. Incomplete `.partial` and BuildPatch staging cache exclusion (`ExcludesIncompleteFabCache`)
7. Deterministic local folder ID normalization (`LocalFolderIdIsDeterministic`)
8. Read-only package header inspection: non-package magic, cooked/unversioned, and too-new UE5 versions (`PackageInspectorReadsHeadersSafely`)
9. UE 5.5–5.9 engine version table parity with the running engine (`EngineVersionTableMatchesRunningEngine`)
10. Payload compatibility check handling non-package, cooked, and too-new files (`CompatibilityCheckOnPayload`)

The automation uses isolated temporary files and catalogs and never scans the machine's real Fab cache.

Not verified by headless automation: interactive Slate rendering, live Fab downloads, process termination mid-copy, shared-vault concurrent editing, or Mac/Linux. Core supports one editor instance per vault.

Reproduce from the repository with PowerShell 7:

```powershell
./Scripts/Check-Release.ps1
foreach ($version in '5.5','5.6','5.7','5.8','5.9') {
    ./Scripts/Test-LocalVault.ps1 -UnrealRoot "C:/Program Files/Epic Games/UE_$version"
}
```
