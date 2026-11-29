param(
    [Parameter(Mandatory)] [string] $BuildDirectory,
    [Parameter(Mandatory)] [string] $CyInstall,
    [string] $OutputDirectory = 'dist',
    [string] $Previous,
    [string] $CyInstallerSources = (Join-Path $PSScriptRoot '../../CyInstaller'),
    [string] $CMake = 'cmake',
    [string] $CurlNotice
)

$ErrorActionPreference = 'Stop'
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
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
$versionEntry = Select-String -LiteralPath (Join-Path $build 'CMakeCache.txt') -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(\d+\.\d+\.\d+)$'
if (-not $versionEntry) { throw 'Configure the Windows release build before creating the installer.' }
$version = $versionEntry.Matches[0].Groups[1].Value
$stage = Join-Path $build ('cyinstaller-' + [Guid]::NewGuid().ToString('N'))
$app = Join-Path $stage 'app'
$spec = Join-Path $stage 'manifest'
$assets = Join-Path $spec 'assets'
$null = New-Item -ItemType Directory -Path $assets -Force
$manifest = Join-Path $spec 'cyinstaller.json'
Copy-Item -LiteralPath (Join-Path $repo '.cyinstaller/cyinstaller.json') -Destination $manifest
Copy-Item -LiteralPath (Join-Path $repo 'assets/branding/cyhub.ico') -Destination $assets
Copy-Item -LiteralPath (Join-Path $repo 'LICENSE') -Destination (Join-Path $assets 'LICENSE.txt')

& $CMake --install $build --config Release --component CyHub --prefix $app
if ($LASTEXITCODE) { throw 'Staging the CyHub distribution failed.' }
$notices = Join-Path $app 'licenses/CyInstaller'
$null = New-Item -ItemType Directory -Path $notices
Copy-Item -LiteralPath (Join-Path $CyInstallerSources 'LICENSE') -Destination $notices
Get-ChildItem -LiteralPath (Join-Path $CyInstallerSources 'licenses') -File -Filter '*.txt' |
    Copy-Item -Destination $notices
if ($CurlNotice) { Copy-Item -LiteralPath $CurlNotice -Destination (Join-Path $app 'licenses/curl.txt') -Force }
if ((Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).signing.mode -ne 'github') {
    throw 'This distribution requires the explicit GitHub trust mode.'
}
& $engine manifest validate $manifest
if ($LASTEXITCODE) { throw 'Invalid CyHub CyInstaller manifest.' }
$arguments = @('release', '--manifest', $manifest, '--changelog', (Join-Path $repo 'CHANGELOG.md'),
    '--app-dir', $app, '--version', $version, '--out', $output, '--platform', 'win-x64', '--no-websetup')
if ($Previous) {
    $arguments += @('--previous', (Resolve-Path -LiteralPath $Previous).Path)
}
& $engine @arguments
if ($LASTEXITCODE) { throw 'CyInstaller could not build the GitHub-mode CyHub release.' }
Get-ChildItem -LiteralPath $output -File | Select-Object Name, Length
if (-not $stage.StartsWith($build.TrimEnd([char]92) + [char]92, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Invalid staging cleanup path.'
}
Remove-Item -LiteralPath $stage -Recurse -Force
