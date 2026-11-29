[CmdletBinding(DefaultParameterSetName = 'Build')]
param(
    [Parameter(Mandatory, ParameterSetName = 'Build')] [string] $BuildDirectory,
    [Parameter(Mandatory, ParameterSetName = 'Payload')] [string] $AppDirectory,
    [Parameter(Mandatory, ParameterSetName = 'Payload')] [ValidatePattern('^\d+\.\d+\.\d+$')] [string] $Version,
    [Parameter(Mandatory)] [string] $CyInstall,
    [string] $OutputDirectory = 'dist',
    [string] $Previous,
    [string] $CyInstallerSources = (Join-Path $PSScriptRoot '../../CyInstaller'),
    [string] $CMake = 'cmake',
    [string] $CurlNotice
)

$ErrorActionPreference = 'Stop'
$reuse = $PSCmdlet.ParameterSetName -eq 'Payload'
if ($reuse) {
    $sourceApp = (Resolve-Path -LiteralPath $AppDirectory).Path
    if (-not (Test-Path -LiteralPath (Join-Path $sourceApp 'CyHub.exe') -PathType Leaf) -or
        (Test-Path -LiteralPath (Join-Path $sourceApp '_cyinstall'))) {
        throw 'Supply the extracted application payload, without an installed/portable _cyinstall directory.'
    }
} else {
    $build = (Resolve-Path -LiteralPath $BuildDirectory).Path
}
$engine = (Resolve-Path -LiteralPath $CyInstall).Path
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$lock = Get-Content -LiteralPath (Join-Path $repo '.cyinstaller/engine.lock.json') -Raw | ConvertFrom-Json
foreach ($name in @('cyinstall.exe', 'cyinstall-ui.exe')) {
    $binary = Join-Path (Split-Path -Parent $engine) $name
    if ((Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash -ne $lock.platforms.'win-x64'.executables.$name) {
        throw "CyInstaller SHA-256 mismatch: $name"
    }
}
if (-not (Test-Path -LiteralPath (Join-Path (Split-Path -Parent $engine) 'cyinstall-ui.exe') -PathType Leaf)) {
    throw 'Place cyinstall-ui.exe next to cyinstall.exe before packaging.'
}
$null = New-Item -ItemType Directory -Path $OutputDirectory -Force
$output = (Resolve-Path -LiteralPath $OutputDirectory).Path
if (-not $reuse) {
    $versionEntry = Select-String -LiteralPath (Join-Path $build 'CMakeCache.txt') -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(\d+\.\d+\.\d+)$'
    if (-not $versionEntry) { throw 'Configure the Windows release build before creating the installer.' }
    $Version = $versionEntry.Matches[0].Groups[1].Value
}
$stageRoot = Join-Path $repo 'build'
$stage = Join-Path $stageRoot ('cyinstaller-' + [Guid]::NewGuid().ToString('N'))
$app = Join-Path $stage 'app'
$spec = Join-Path $stage 'manifest'
$assets = Join-Path $spec 'assets'
$null = New-Item -ItemType Directory -Path $assets -Force
$manifest = Join-Path $spec 'cyinstaller.json'
try {
Copy-Item -LiteralPath (Join-Path $repo '.cyinstaller/cyinstaller.json') -Destination $manifest
Copy-Item -LiteralPath (Join-Path $repo 'assets/branding/cyhub.ico') -Destination $assets
Copy-Item -LiteralPath (Join-Path $repo 'LICENSE') -Destination (Join-Path $assets 'LICENSE.txt')

if ($reuse) {
    Copy-Item -LiteralPath $sourceApp -Destination $app -Recurse
} else {
    & $CMake --install $build --config Release --component CyHub --prefix $app
    if ($LASTEXITCODE) { throw 'Staging the CyHub distribution failed.' }
}
$notices = Join-Path $app 'licenses/CyInstaller'
if ($reuse) {
    if (-not (Test-Path -LiteralPath (Join-Path $notices 'LICENSE') -PathType Leaf)) { throw 'Retain the CyInstaller notices from the validated payload.' }
} else {
    $null = New-Item -ItemType Directory -Path $notices -Force
    Copy-Item -LiteralPath (Join-Path $CyInstallerSources 'LICENSE') -Destination $notices
    Get-ChildItem -LiteralPath (Join-Path $CyInstallerSources 'licenses') -File -Filter '*.txt' |
        Copy-Item -Destination $notices
}
if ($CurlNotice) { Copy-Item -LiteralPath $CurlNotice -Destination (Join-Path $app 'licenses/curl.txt') -Force }
if ((Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).signing.mode -ne 'github') {
    throw 'This distribution requires the explicit GitHub trust mode.'
}
& $engine manifest validate $manifest
if ($LASTEXITCODE) { throw 'Invalid CyHub CyInstaller manifest.' }
$arguments = @('release', '--manifest', $manifest, '--changelog', (Join-Path $repo 'CHANGELOG.md'),
    '--app-dir', $app, '--version', $Version, '--out', $output, '--platform', 'win-x64', '--no-websetup')
if ($Previous) {
    $arguments += @('--previous', (Resolve-Path -LiteralPath $Previous).Path)
}
& $engine @arguments
if ($LASTEXITCODE) { throw 'CyInstaller could not build the GitHub-mode CyHub release.' }
Get-ChildItem -LiteralPath $output -File | Select-Object Name, Length
} finally {
if (-not [IO.Path]::GetFullPath($stage).StartsWith([IO.Path]::GetFullPath($stageRoot).TrimEnd([char]92) + [char]92, [StringComparison]::OrdinalIgnoreCase) -or
    (Get-Item -LiteralPath $stage).Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
    throw 'Invalid staging cleanup path.'
}
Remove-Item -LiteralPath $stage -Recurse -Force
}
