param(
    [Parameter(Mandatory)][ValidateSet('Debug', 'RelWithDebInfo')][string]$Configuration,
    [Parameter(Mandatory)][string]$Destination
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Destination = [IO.Path]::GetFullPath($Destination)
if (Test-Path -LiteralPath $Destination) { throw "SDK staging directory already exists: $Destination" }
$build = Join-Path $root 'build/x64/Editors-Windows'
$binary = Join-Path $build "bin/$Configuration"
$targets = @('LevelEditor', 'ActorEditor', 'ParticlesEditor', 'ShaderEditor', 'xrLevelBuilder', 'xrCompress')
foreach ($target in $targets) {
    if (!(Test-Path -LiteralPath (Join-Path $binary "$target.exe") -PathType Leaf)) {
        throw "Required SDK executable missing: $target.exe ($Configuration)"
    }
}

New-Item -ItemType Directory -Path $Destination | Out-Null
$archive = Join-Path ([IO.Path]::GetTempPath()) "modeix-sdk-$([guid]::NewGuid()).zip"
try {
    $commit = git -C $root rev-parse HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Cannot identify SDK source commit' }
    if ($env:GITHUB_SHA -and $commit -ne $env:GITHUB_SHA) { throw 'SDK source commit differs from workflow SHA' }
    git -C $root archive --format=zip --output=$archive $commit -- gamedata rawdata .xrignore ActorEditorLevel.cform fs.ltx fsfactory.ltx fsgame.ltx util/link-modeix-sdk.ps1 LICENSE.md NOTICE.md doc/LICENSE.rus.md doc/licenses doc/modeix-sdk.rus.md src/3rd-party/dxerr/license.txt
    if ($LASTEXITCODE -ne 0) { throw 'Failed to archive tracked SDK assets and notices' }
    Expand-Archive -LiteralPath $archive -DestinationPath $Destination
} finally {
    if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive }
}

$bin = New-Item -ItemType Directory -Path (Join-Path $Destination 'bin')
Get-ChildItem -LiteralPath $binary -File | Where-Object { $_.Extension -in '.exe', '.dll' } |
    Copy-Item -Destination $bin.FullName

# Preserve license texts shipped with restored packages, keeping their paths
# separate to avoid collisions (e.g., multiple LICENSE.txt files).
$packages = Join-Path $build 'packages'
if (Test-Path -LiteralPath $packages -PathType Container) {
    Get-ChildItem -LiteralPath $packages -File -Recurse | Where-Object {
        $_.Name -match '^(licen[cs]e|notice|copying|copyright|thirdpartynotices)([._-].*)?$'
    } | ForEach-Object {
        $relative = [IO.Path]::GetRelativePath($packages, $_.FullName)
        $out = Join-Path $Destination "third-party-notices/$relative"
        New-Item -ItemType Directory -Path (Split-Path -Parent $out) -Force | Out-Null
        Copy-Item -LiteralPath $_.FullName -Destination $out
    }
}

[ordered]@{
    product = 'Mode-IX SDK'
    repository = 'modexteam/modeix_engine'
    sourceCommit = $commit
    configurePreset = 'Editors-x64-Windows'
    configuration = $Configuration
    binaries = @(Get-ChildItem -LiteralPath $bin.FullName -File | Sort-Object Name | Select-Object -ExpandProperty Name)
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $Destination 'sdk-build.json') -Encoding utf8
