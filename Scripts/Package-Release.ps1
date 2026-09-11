#requires -Version 7.0
param(
    [Parameter(Mandatory)][string[]]$PackagePaths,
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot
& "$PSScriptRoot/Check-Release.ps1"
if (Test-Path -LiteralPath $OutputDirectory) { throw 'Choose a new output directory; existing release artifacts are preserved.' }
New-Item -ItemType Directory -Path $OutputDirectory | Out-Null
$versions = @()
foreach ($package in $PackagePaths) {
    $descriptor = Get-Content "$package/LocalVault.uplugin" -Raw | ConvertFrom-Json
    $version = ($descriptor.EngineVersion -split '\.')[0..1] -join '.'
    if ($version -notin @('5.5','5.6','5.7','5.8') -or $version -in $versions -or $descriptor.VersionName -ne '0.1') { throw "Invalid package: $package" }
    if (-not (Test-Path "$package/Binaries/Win64/UnrealEditor-LocalVault.dll")) { throw 'Package is missing its editor binary.' }
    # Require the tested package source to match the release checkout.
    foreach ($file in Get-ChildItem "$repo/Plugins/LocalVault/Source" -Recurse -File) {
        $relative = [IO.Path]::GetRelativePath("$repo/Plugins/LocalVault", $file.FullName)
        if ((Get-FileHash $file.FullName).Hash -ne (Get-FileHash (Join-Path $package $relative)).Hash) { throw "Stale package source: $relative" }
    }
    $stage = Join-Path $OutputDirectory "Stage-$version/LocalVault"
    New-Item -ItemType Directory -Path $stage -Force | Out-Null
    Copy-Item -Path "$package/*" -Destination $stage -Recurse
    # Documentation may gain validation results after compilation.
    Copy-Item "$repo/Plugins/LocalVault/Docs" $stage -Recurse -Force
    Copy-Item "$repo/Plugins/LocalVault/README.md","$repo/Plugins/LocalVault/LICENSE" $stage -Force
    $archive = Join-Path $OutputDirectory "LocalVault-Core-0.1-UE-$version-Win64.zip"
    Compress-Archive -LiteralPath $stage -DestinationPath $archive -CompressionLevel Optimal
    $versions += $version
}
if ($versions.Count -ne 4) { throw 'Expected a tested package for all four supported engines.' }
$sourceArchive = Join-Path $OutputDirectory 'LocalVault-Core-0.1-Source.zip'
& git -C $repo archive --format=zip --prefix=LocalVault/ "--output=$sourceArchive" 'HEAD:Plugins/LocalVault'
if ($LASTEXITCODE -ne 0) { throw 'Source archive failed.' }
$checksums = Get-ChildItem $OutputDirectory -Filter '*.zip' -File | Sort-Object Name | ForEach-Object {
    "$((Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant())  $($_.Name)"
}
$checksums | Set-Content (Join-Path $OutputDirectory 'SHA256SUMS.txt') -Encoding utf8
Write-Host "Release artifacts ready: $OutputDirectory"
