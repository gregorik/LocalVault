#requires -Version 7.0
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot
$plugin = Join-Path $repo 'Plugins/LocalVault'
$descriptor = Get-Content "$plugin/LocalVault.uplugin" -Raw | ConvertFrom-Json
if ($descriptor.VersionName -ne '0.2' -or $descriptor.Version -ne 2) { throw 'Release version mismatch (expected 0.2 / Version 2).' }
if ($descriptor.CanContainContent -or $descriptor.Installed) { throw 'Core is source-buildable and contains no mounted content.' }
if ($descriptor.Plugins) { throw 'Core must not require Fab or EOS plugins.' }
if (@($descriptor.SupportedTargetPlatforms).Count -ne 1 -or $descriptor.SupportedTargetPlatforms[0] -ne 'Win64') { throw 'Platform claim mismatch.' }

$source = (Get-ChildItem "$plugin/Source" -Recurse -File | ForEach-Object { Get-Content $_.FullName -Raw }) -join "`n"
$forbidden = @(
    'HttpModule', 'IHttpRequest', 'EOSSDK', 'EOSShared', 'EOS_',
    'ResolveFabAuthToken', 'StartRemoteLibrarySync', 'RestoreAssetsToProject',
    'ExportTeamMetadata', 'RetryLastFailedJob', 'StartFabDownloadWatch',
    'PruneBackupVersions', 'LocalVaultSafetyScanner', 'LocalVaultQuarantine',
    'LocalVaultTrialRunner', 'LocalVaultAuditCommandlet', 'LocalVaultPriceWatch'
)
foreach ($symbol in $forbidden) {
    if ($source.Contains($symbol)) { throw "Commercial-only implementation or network dependency found: $symbol" }
}
if ($source.Contains('All Rights Reserved')) { throw 'Source must use the MIT OSS license header.' }
if ((Get-Content "$repo/LICENSE" -Raw) -ne (Get-Content "$plugin/LICENSE" -Raw)) { throw 'Packaged license differs.' }

$requiredAssets = @(
    "$repo/Docs/localvault-logo.png",
    "$plugin/Docs/localvault-logo.png",
    "$plugin/Resources/Icon128.png",
    "$plugin/Resources/Icons/logo.svg"
)
foreach ($asset in $requiredAssets) {
    if (-not (Test-Path -LiteralPath $asset)) { throw "Missing required branding asset: $asset" }
}

$matrix = Get-Content "$plugin/Docs/FEATURES.md"
if (@($matrix | Where-Object { $_ -match '^\| \d+ \|' }).Count -ne 20) { throw 'Expected 20 documented feature groups.' }
if (Get-ChildItem $plugin -Recurse -File -Include *.uasset,*.umap) { throw 'Unexpected engine content.' }
Write-Host 'Release metadata, OSS boundary, branding, license, and content checks passed.'
