#requires -Version 7.0
param(
    [Parameter(Mandatory)][string]$UnrealRoot,
    [switch]$SkipBuild,
    [string]$PackagePath
)
$ErrorActionPreference = 'Stop'
if (-not $IsWindows) { throw 'The 0.2 release is validated on Windows only.' }
$repo = Split-Path $PSScriptRoot
$engine = Get-Content (Join-Path $UnrealRoot 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
$version = "$($engine.MajorVersion).$($engine.MinorVersion)"
if ($version -notin @('5.5', '5.6', '5.7', '5.8', '5.9')) { throw "Unsupported engine: $version" }
$run = Join-Path $repo "Saved/Tests-$version-$([Guid]::NewGuid().ToString('N'))"
if (-not $PackagePath) { $PackagePath = Join-Path $run 'Package' }
if (-not $SkipBuild) {
    if (Test-Path -LiteralPath $PackagePath) { throw 'Choose a new package directory; existing packages are preserved.' }
    $buildArgs = @('BuildPlugin', "-Plugin=$repo/Plugins/LocalVault/LocalVault.uplugin", "-Package=$PackagePath", '-TargetPlatforms=Win64', '-Rocket')
    & (Join-Path $UnrealRoot 'Engine/Build/BatchFiles/RunUAT.bat') @buildArgs
    if ($LASTEXITCODE -ne 0) { throw 'BuildPlugin failed.' }
}
if (-not (Test-Path "$PackagePath/Binaries/Win64/UnrealEditor-LocalVault.dll")) { throw 'Missing editor binary.' }
$project = Join-Path $run 'Host'
$plugin = Join-Path $project 'Plugins/LocalVault'
New-Item -ItemType Directory -Path $plugin -Force | Out-Null
Copy-Item -Path "$PackagePath/*" -Destination $plugin -Recurse
$hostFile = Join-Path $project 'CoreTests.uproject'
@{
    FileVersion = 3
    EngineAssociation = $version
    Plugins = @(@{ Name = 'LocalVault'; Enabled = $true; SupportedTargetPlatforms = @('Win64') })
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $hostFile -Encoding utf8
$config = Join-Path $project 'Config'
New-Item -ItemType Directory -Path $config | Out-Null
# Each run has its own index and payload roots. Never scan the user's Fab cache during tests.
@"
[/Script/LocalVault.LocalVaultSettings]
bScanCacheOnStartup=False
LocalVaultStoragePath=(Path="$($run.Replace('\','/'))/Vault")
FabCachePath=(Path="$($run.Replace('\','/'))/Cache")
"@ | Set-Content -LiteralPath (Join-Path $config 'DefaultEditorPerProjectUserSettings.ini') -Encoding utf8
$report = Join-Path $run 'Reports'
& (Join-Path $UnrealRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') $hostFile -Unattended -NullRHI -NoSplash -NoSound '-ExecCmds=Automation RunTests LocalVault.Core.;Quit' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$report"
if ($LASTEXITCODE -ne 0) { throw "Editor failed. Reports: $report" }
$result = Get-Content (Join-Path $report 'index.json') -Raw | ConvertFrom-Json
if ($result.failed -ne 0 -or $result.succeeded -ne 10 -or $result.notRun -gt 0) {
    throw "Expected 10 passing tests (got succeeded=$($result.succeeded), failed=$($result.failed), notRun=$($result.notRun)). Reports: $report"
}
Write-Host "PASS: UE $version ($($engine.MajorVersion).$($engine.MinorVersion).$($engine.PatchVersion), CL $($engine.Changelist)), 10/10 tests. Package: $PackagePath; Reports: $report"
