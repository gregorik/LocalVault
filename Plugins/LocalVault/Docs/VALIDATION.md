# Release 0.1 validation

Verified on Windows on 2026-09-11 against the final release source.

| Engine installation | BuildPlugin / Win64 editor binary | Automation |
| --- | --- | --- |
| 5.5.4, changelist 40574608 | Pass | 6/6; 0 warnings, failures, or skipped tests |
| 5.6.1, changelist 44394996 | Pass | 6/6; 0 warnings, failures, or skipped tests |
| 5.7.4, changelist 51494982 | Pass | 6/6; 0 warnings, failures, or skipped tests |
| 5.8.2, changelist 56702186 | Pass | 6/6; 0 warnings, failures, or skipped tests |

The six tests cover directory backup and v3 manifests, single-file tampering and
wrong-asset manifests, repeated backup preservation and cancellation, overlapping
and missing paths, legacy index/organization decoding and corruption rejection,
and incomplete Fab cache/staging exclusion.

The automation uses isolated temporary files and catalogs. It never scans the
machine's real Fab cache. Release packaging checks every packaged source file
against the checkout before creating the binary archives.

Unreal 5.7 selected the installed VS 2026 compiler and emitted a non-preferred
compiler warning plus deprecation warnings from engine headers. Compilation and
the six tests succeeded. Other release builds used the installed VS 2022
toolchains. These are native Win64 builds, not evidence of Mac/Linux support.

Not verified: interactive Slate behavior, a real Fab download, process termination
during a copy, shared-vault concurrent editing, or Mac/Linux. Core supports one
editor instance per vault. A successful checksum validates bytes at check time,
not the authenticity or completeness of an upstream asset download.

Reproduce from the repository with PowerShell 7:

```powershell
foreach ($version in '5.5','5.6','5.7','5.8') {
    ./Scripts/Test-LocalVault.ps1 -UnrealRoot "F:/Epic Games/UE_$version"
}
./Scripts/Check-Release.ps1
```
