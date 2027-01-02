# Start a linked SDK session. Game content is shared in place, not copied.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [string]$SdkRoot = (Split-Path -Parent $PSScriptRoot),
    [switch]$ConfigureOnly
)
$ErrorActionPreference = 'Stop'
$game = (Resolve-Path -LiteralPath $GameRoot).ProviderPath
$sdk = (Resolve-Path -LiteralPath $SdkRoot).ProviderPath
$engine = Join-Path $game 'bin\xrEngine.exe'
$editor = Join-Path $sdk 'bin\LevelEditor.exe'
foreach ($file in @($engine, $editor, (Join-Path $sdk 'fs.ltx'), (Join-Path $sdk 'fsgame.ltx'))) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Required Mode-IX file not found: $file" }
}
# FS LTX has an ANSI parser with no quoting for its field delimiters.
$root = $game.TrimEnd('\') + '\'
if ($root -match '[|=;\r\n]' -or $root.Length -gt 230) { throw 'Game folder is too long or contains FS delimiters.' }
$encoding = [Text.Encoding]::GetEncoding([Globalization.CultureInfo]::CurrentCulture.TextInfo.ANSICodePage)
if ($encoding.GetString($encoding.GetBytes($root)) -cne $root) { throw 'Game folder is not representable in the current Windows ANSI code page.' }

function Write-LinkedFs([string]$template, [string]$output) {
    $lines = [IO.File]::ReadAllLines((Join-Path $sdk $template), $encoding)
    $result = [Collections.Generic.List[string]]::new()
    foreach ($line in $lines) {
        if ($line -match '^\$(arch_dir(?:_\w+)?|game_arch_mp)\$\s*=' ) { continue }
        if ($line -match '^\$game_data\$\s*=') {
            $result.Add('$game_content_root$ = false| false| ' + $root)
            foreach ($dir in @('mp','levels','resources','localization','patches')) {
                $alias = if ($dir -eq 'mp') { 'game_arch_mp' } else { "arch_dir_$dir" }
                $result.Add('$' + $alias + '$ = false| false| $game_content_root$| ' + $dir + '\')
            }
            $result.Add('$game_data$ = true| true| $game_content_root$| gamedata\')
            $result.Add('$arch_dir_addons$ = true| false| $game_content_root$| ixr_addons\')
        } else { $result.Add($line) }
    }
    [IO.File]::WriteAllLines((Join-Path $sdk $output), $result, $encoding)
}
Write-LinkedFs 'fs.ltx' 'fs_sdk_linked.ltx'
Write-LinkedFs 'fsgame.ltx' 'fsgame_sdk_linked.ltx'
Write-Host "Shared content: $game\gamedata and $game\ixr_addons"
Write-Host 'SDK builds target the linked installation. Close the editor before relinking.'
if (!$ConfigureOnly) {
    $prior = $env:MODEIX_SDK_GAME_EXE
    try {
        $env:MODEIX_SDK_GAME_EXE = $engine
        Start-Process -FilePath $editor -WorkingDirectory $sdk
    } finally { $env:MODEIX_SDK_GAME_EXE = $prior }
}
