<#
.SYNOPSIS
Adds the faithful mood to an existing GTA IV RTX install, or removes it again.

.DESCRIPTION
The RTX mod itself has to calculate the look for each hour, weather and place, so we need a changed version of it. This script
downloads the source from our fork, builds it on this computer and puts it into the game. It first saves a copy of every file that
it replaces.

.EXAMPLE
.\install.ps1 -Game "D:\Steam\steamapps\common\Grand Theft Auto IV\GTAIV"

.EXAMPLE
.\install.ps1 -Game "D:\Steam\steamapps\common\Grand Theft Auto IV\GTAIV" -Uninstall
#>
[CmdletBinding()]
param(
    [string]$Game,
    [switch]$Uninstall,
    # A zip file or folder with the source of our fork, instead of the download
    [string]$Source
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$ModVersion = '1.8.0'
$SourceUrl = 'https://github.com/Jorl17/gta4-rtx/archive/refs/tags/faithful-mood-1.1.zip' # our fork of the RTX mod
$SourceHash = '0D616914513A0644DB186A4AC1EF301520C94A8631EA058015A2F211094D6FBF' # what Get-ZipHash returns for the source that we tested
$ReleasedModSize = 6910976 # bytes of a_gta4-rtx.asi in the release
$BackupName = 'faithful-mood-backup'
$ReleaseUrl = 'https://github.com/Jorl17/gtaiv-rtx-faithful-mood/releases/latest'
$Utf8 = New-Object System.Text.UTF8Encoding $false

# What we copy into the game, from this repository
$Copies = [ordered]@{
    'filter\liberty_look.remixfx.slang'          = 'remix-shaders\liberty_look.remixfx.slang'
    'filter\liberty_look.remixfx.fade.spv'       = 'remix-shaders\liberty_look.remixfx.fade.spv'
    'filter\liberty_look.remixfx.prepare.spv'    = 'remix-shaders\liberty_look.remixfx.prepare.spv'
    'filter\liberty_look.remixfx.collect.spv'    = 'remix-shaders\liberty_look.remixfx.collect.spv'
    'filter\liberty_look.remixfx.spread.spv'     = 'remix-shaders\liberty_look.remixfx.spread.spv'
    'filter\liberty_look.remixfx.main.spv'       = 'remix-shaders\liberty_look.remixfx.main.spv'
    'street-materials\0_original_streets\mod.usda' = 'rtx-remix\mods\0_original_streets\mod.usda'
    'indoor-lights\AppRecipes.IndoorLights.asi'  = 'plugins\AppRecipes.IndoorLights.asi'
    'indoor-lights\AppRecipes.IndoorLights.ini'  = 'plugins\AppRecipes.IndoorLights.ini'
}
# The settings that the look needs. The README explains them
$RemixSettings = [ordered]@{
    'rtx.skyMode' = '0'
    'rtx.volumetrics.enableTemporalResampling' = 'False'
    'rtx.wet.albedoDarkening' = '0'
    'rtx.wet.puddleDarkening' = '1'
    'rtx.rayreconstruction.preset' = '5'
}
$ModSettings = [ordered]@{
    'timecycle_use_remix_atmos_system' = 'false'
    'timecycle_skylight_max_offset_bad_weather' = '0.00'
    'gta_rmptfx_litsprite_alpha_scalar' = '0.40'
    'gta_rmptfx_litsprite_unlit' = 'false'
}
$SettingsFiles = [ordered]@{
    'rtx.conf' = $RemixSettings
    'user.conf' = $RemixSettings
    'rtx_comp\comp_settings.toml' = $ModSettings
}

function Write-Step([string]$Text) { Write-Host "`n$Text" -ForegroundColor Cyan }

function Find-Game {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue)
    $libraries = @()
    if ($steam) {
        $libraries += $steam.SteamPath
        $list = Join-Path $steam.SteamPath 'steamapps\libraryfolders.vdf'
        if (Test-Path -LiteralPath $list) { $libraries += [regex]::Matches([IO.File]::ReadAllText($list), '"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value -replace '\\\\', '\' } }
    }
    foreach ($library in $libraries) {
        $folder = Join-Path $library 'steamapps\common\Grand Theft Auto IV\GTAIV'
        if (Test-Path -LiteralPath (Join-Path $folder 'a_gta4-rtx.asi')) { return $folder }
    }
    return $null
}

function Assert-Game([string]$Folder, [string[]]$Files) {
    foreach ($file in $Files) {
        if (-not (Test-Path -LiteralPath (Join-Path $Folder $file))) { throw "'$Folder' has no $file. Install the RTX mod $ModVersion first, and start the game with it once." }
    }
    if (Get-Process -Name GTAIV, NvRemixBridge -ErrorAction SilentlyContinue) { throw 'Close GTA IV first.' }
    $test = Join-Path $Folder 'faithful-mood-test.tmp'
    try { [IO.File]::WriteAllText($test, ''); [IO.File]::Delete($test) }
    catch { throw "We cannot write to '$Folder'. Check the permissions of the folder and the free space on the drive." }
}

function Assert-OwnFiles {
    foreach ($file in $Copies.Keys) {
        if (-not (Test-Path -LiteralPath (Join-Path $Here $file))) { throw "$file is missing. Download gtaiv-rtx-faithful-mood.zip from $ReleaseUrl, unpack all of it and run Install.cmd from the unpacked folder." }
    }
}

function Find-MSBuild {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $found = $null
    if (Test-Path -LiteralPath $vswhere) { $found = & $vswhere -latest -products * -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1 }
    $kits = Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots' -ErrorAction SilentlyContinue
    $hasSdk = $kits -and $kits.PSObject.Properties['KitsRoot10'] -and (Test-Path -Path (Join-Path $kits.KitsRoot10 'Include\*\um\Windows.h'))
    if (-not $found -or -not $hasSdk) {
        throw @'
To build the RTX mod you need the free "Build Tools for Visual Studio 2022" with "Desktop development with C++".
You can install them with this command, and then start this script again:

winget install Microsoft.VisualStudio.2022.BuildTools --override "--passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
'@
    }
    return $found
}

# Returns one SHA-256 for the names and contents of all files in a zip. We do not use the hash of the zip itself, because GitHub
# creates the zip on demand and can compress it differently.
function Get-ZipHash([string]$Zip) {
    $sha = [Security.Cryptography.SHA256]::Create()
    $rows = New-Object System.Collections.Generic.List[string]
    $archive = [IO.Compression.ZipFile]::OpenRead($Zip)
    try {
        foreach ($entry in $archive.Entries) {
            if ($entry.FullName.EndsWith('/')) { continue }
            $stream = $entry.Open()
            try { $hash = [BitConverter]::ToString($sha.ComputeHash($stream)) } finally { $stream.Dispose() }
            $rows.Add(($entry.FullName -replace '^[^/]+/', '') + ' ' + $hash)
        }
    }
    finally { $archive.Dispose() }
    $rows.Sort([StringComparer]::Ordinal)
    return [BitConverter]::ToString($sha.ComputeHash($Utf8.GetBytes([string]::Join("`n", $rows)))) -replace '-', ''
}

function Build-Mod([string]$MSBuild, [string]$Work) {
    Write-Step "Getting the source of the RTX mod $ModVersion"
    $folder = Join-Path $Work 'source'
    if ($Source -and (Test-Path -LiteralPath $Source -PathType Container)) { Copy-Item -LiteralPath $Source -Destination $folder -Recurse }
    else {
        if ($Source) { $zip = (Resolve-Path -LiteralPath $Source).ProviderPath }
        else {
            $zip = Join-Path $Work 'source.zip'
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Write-Host $SourceUrl
            try { (New-Object Net.WebClient).DownloadFile($SourceUrl, $zip) }
            catch { throw "The download failed. Check your internet connection and try again. ($($_.Exception.GetBaseException().Message))" }
        }
        Write-Host 'Checking the source'
        Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
        try { $hash = Get-ZipHash $zip } catch { throw 'The source of the RTX mod is damaged. Run Install.cmd again to get it again.' }
        if ($hash -ne $SourceHash) { throw 'The source of the RTX mod is not the version that we tested, so we do not use it.' }
        [IO.Compression.ZipFile]::ExtractToDirectory($zip, (Join-Path $Work 'z'))
        Move-Item -LiteralPath (Get-ChildItem -LiteralPath (Join-Path $Work 'z') -Directory | Select-Object -First 1).FullName -Destination $folder
    }
    Write-Step 'Building the RTX mod. This takes some minutes.'
    $log = Join-Path $Work 'build.log'
    $root = $env:GTA4_STEAM_ROOT
    $env:GTA4_STEAM_ROOT = $null # with it, the build would copy itself into the game
    Push-Location $folder
    try {
        & (Join-Path $folder 'tools\premake5.exe') vs2022 | Out-File -FilePath $log -Encoding utf8
        if ($LASTEXITCODE) { throw "Creating the project failed. See $log" }
        $solution = Get-ChildItem -LiteralPath (Join-Path $folder 'build') -Filter *.sln | Select-Object -First 1
        & $MSBuild $solution.FullName /t:gta4-rtx /p:Configuration=Release /p:Platform=Win32 /m /nologo /v:minimal | Out-File -FilePath $log -Encoding utf8 -Append
        if ($LASTEXITCODE) { throw "Building failed. See $log" }
    }
    finally { Pop-Location; $env:GTA4_STEAM_ROOT = $root }
    $built = Get-ChildItem -LiteralPath (Join-Path $folder 'build') -Recurse -Filter a_gta4-rtx.asi | Select-Object -First 1
    if (-not $built) { throw "The build has no result. See $log" }
    return $built.FullName
}

function Get-ValuePattern([string]$Name) { return '(?m)^' + [regex]::Escape($Name) + '[ \t]*=([^\r\n]*)' }

# Returns the values that we set in a settings file. user.conf only has what the player changed, and it wins over rtx.conf, so there
# we only change the values that it already has.
function Get-OurValues([string]$Name, [string]$OldText) {
    $values = [ordered]@{}
    foreach ($key in $SettingsFiles[$Name].Keys) {
        if ($Name -ne 'user.conf' -or $OldText -match (Get-ValuePattern $key)) { $values[$key] = $SettingsFiles[$Name][$key] }
    }
    return $values
}

# Changes "name = value" lines and keeps the rest of the text as it is
function Get-ChangedText([string]$Text, $Values) {
    foreach ($name in $Values.Keys) {
        $line = "$name = $($Values[$name])"
        $pattern = Get-ValuePattern $name
        if ($Text -match $pattern) { $Text = [regex]::Replace($Text, $pattern, $line) }
        else {
            if ($Text -and -not $Text.EndsWith("`n")) { $Text += "`r`n" }
            $Text += "$line`r`n"
        }
    }
    return $Text
}

# Compares numbers by value, because the same number can be in the file as 0.40 or as 0.4
function Test-SameValue([string]$A, [string]$B) {
    $x = 0.0; $y = 0.0
    $style = [Globalization.NumberStyles]::Float
    $culture = [Globalization.CultureInfo]::InvariantCulture
    if ([double]::TryParse($A, $style, $culture, [ref]$x) -and [double]::TryParse($B, $style, $culture, [ref]$y)) { return [Math]::Abs($x - $y) -lt 0.00001 }
    return $A.Trim() -eq $B.Trim()
}

# Replaces a file instead of writing into it, because another game folder can share it through a hard link
function Copy-New([string]$From, [string]$To) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $To) | Out-Null
    try {
        Copy-Item -LiteralPath $From -Destination "$To.new" -Force
        if (Test-Path -LiteralPath $To) { Remove-Item -LiteralPath $To -Force }
        Move-Item -LiteralPath "$To.new" -Destination $To
    }
    finally { if (Test-Path -LiteralPath "$To.new") { Remove-Item -LiteralPath "$To.new" -Force } }
}

# Puts an old settings file back. When the player changed settings after the install, we keep them and only undo our own values.
function Restore-Settings([string]$Name, [string]$Old, [string]$File) {
    if (-not (Test-Path -LiteralPath $File)) { Copy-New $Old $File; return }
    $before = [IO.File]::ReadAllText($Old)
    $values = Get-OurValues $Name $before
    $text = [IO.File]::ReadAllText($File)
    if ($text -ceq (Get-ChangedText $before $values)) { Copy-New $Old $File; return }
    foreach ($key in $values.Keys) {
        $pattern = Get-ValuePattern $key
        $current = [regex]::Match($text, $pattern)
        if (-not $current.Success -or -not (Test-SameValue $current.Groups[1].Value $values[$key])) { continue }
        $original = [regex]::Match($before, $pattern)
        if ($original.Success) { $text = [regex]::Replace($text, $pattern, $original.Value.Replace('$', '$$')) }
        else { $text = [regex]::Replace($text, $pattern + '\r?\n?', '') }
    }
    [IO.File]::WriteAllText($File, $text, $Utf8)
    Write-Host "Keeping the settings that you changed in $Name"
}

function Restore-Game([string]$Backup) {
    foreach ($row in [IO.File]::ReadAllLines((Join-Path $Backup 'files.txt'))) {
        $kind, $target = $row -split ' ', 2
        $file = Join-Path $Game $target
        if ($kind -eq 'new') {
            if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file -Force }
            continue
        }
        $old = Join-Path $Backup $target
        if ((Test-Path -LiteralPath $file) -and (Get-FileHash -LiteralPath $file).Hash -eq (Get-FileHash -LiteralPath $old).Hash) { continue }
        if ($SettingsFiles.Contains($target)) { Restore-Settings $target $old $file } else { Copy-New $old $file }
    }
    foreach ($folder in 'rtx-remix\mods\0_original_streets', 'remix-shaders') {
        $path = Join-Path $Game $folder
        if ((Test-Path -LiteralPath $path) -and -not (Get-ChildItem -LiteralPath $path -Force)) { Remove-Item -LiteralPath $path -Force }
    }
    Remove-Item -LiteralPath $Backup -Recurse -Force
}

function Save-OldFiles([string]$Backup, [string[]]$Targets) {
    New-Item -ItemType Directory -Force -Path $Backup | Out-Null
    $rows = foreach ($target in $Targets) {
        $file = Join-Path $Game $target
        if (Test-Path -LiteralPath $file) {
            $copy = Join-Path $Backup $target
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $copy) | Out-Null
            Copy-Item -LiteralPath $file -Destination $copy
            "replaced $target"
        }
        else { "new $target" }
    }
    # We write the list last, so a backup with a list is complete
    [IO.File]::WriteAllLines((Join-Path $Backup 'files.txt'), [string[]]$rows, $Utf8)
}

function Copy-Mood([string]$Built, [string]$Backup, [string[]]$Kept) {
    Copy-New $Built (Join-Path $Game 'a_gta4-rtx.asi')
    foreach ($from in $Copies.Keys) {
        if ($Kept -contains $Copies[$from]) { Write-Host "Keeping your $($Copies[$from])"; continue }
        Copy-New (Join-Path $Here $from) (Join-Path $Game $Copies[$from])
    }
    # RTX Remix compiles a filter again when its source is newer than the compiled files, and the compiler is not part of the mod
    (Get-Item -LiteralPath (Join-Path $Game 'remix-shaders\liberty_look.remixfx.slang')).LastWriteTime = (Get-Date).AddYears(-1)
    foreach ($name in $SettingsFiles.Keys) {
        $old = Join-Path $Backup $name
        if (-not (Test-Path -LiteralPath $old)) { continue }
        $text = [IO.File]::ReadAllText($old)
        $values = Get-OurValues $name $text
        if (-not $values.Count) { continue }
        $file = Join-Path $Game $name
        Copy-New $old $file
        [IO.File]::WriteAllText($file, (Get-ChangedText $text $values), $Utf8)
    }
}

function Undo-Install([string]$Backup) {
    try {
        if (Test-Path -LiteralPath (Join-Path $Backup 'files.txt')) { Restore-Game $Backup }
        elseif (Test-Path -LiteralPath $Backup) { Remove-Item -LiteralPath $Backup -Recurse -Force }
        Write-Host "`nThe install did not finish. We put your old files back, so the game is as it was before." -ForegroundColor Yellow
    }
    catch { Write-Host "`nThe install did not finish, and we could not put every file back: $($_.Exception.Message)`nRun Uninstall.cmd to try again. Your old files are in $Backup." -ForegroundColor Yellow }
}

function Install-Mood {
    $backup = Join-Path $Game $BackupName
    if (Test-Path -LiteralPath (Join-Path $backup 'files.txt')) { throw 'The faithful mood is already installed, or an install was interrupted. Run Uninstall.cmd first.' }
    Assert-Game $Game @('GTAIV.exe', 'a_gta4-rtx.asi', 'rtx.conf')
    Assert-OwnFiles
    if ((Get-Item -LiteralPath (Join-Path $Game 'a_gta4-rtx.asi')).Length -ne $ReleasedModSize) { throw "The RTX mod in the game is not version $ModVersion as released. This version of the faithful mood only fits that one." }
    $settings = Join-Path $Game 'rtx_comp\comp_settings.toml'
    if (-not (Test-Path -LiteralPath $settings) -or -not (Select-String -LiteralPath $settings -Pattern '^timecycle_use_remix_atmos_system' -Quiet)) { throw 'Start the game with the RTX mod once and close it again. Then its settings file is complete, and you can run this script again.' }
    $msbuild = Find-MSBuild

    $work = Join-Path $env:TEMP ('gta4-mood-' + [Guid]::NewGuid().ToString('N').Substring(0, 8)) # short, because the compiler cannot handle long paths
    New-Item -ItemType Directory -Path $work | Out-Null
    # We use finally and not catch in this function, because it also runs after Ctrl+C
    $built = $null
    try { $built = Build-Mod $msbuild $work }
    finally {
        if (-not $built) {
            Write-Host "`nThe install stopped before we changed anything in the game." -ForegroundColor Yellow
            # We keep the folder when it has a build log, because the error message refers to it
            if (-not (Test-Path -LiteralPath (Join-Path $work 'build.log'))) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
        }
    }

    $kept = @($Copies.Values | Where-Object { $_ -like '*.ini' -and (Test-Path -LiteralPath (Join-Path $Game $_)) }) # the player's own values
    $present = @($SettingsFiles.Keys | Where-Object { Test-Path -LiteralPath (Join-Path $Game $_) })
    $targets = @('a_gta4-rtx.asi') + $present + @($Copies.Values | Where-Object { $kept -notcontains $_ })
    $done = $false
    try {
        Write-Step 'Saving the files that we replace'
        Save-OldFiles $backup $targets
        Write-Step 'Installing'
        Copy-Mood $built $backup $kept
        $done = $true
    }
    finally {
        if (-not $done) { Undo-Install $backup }
        Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
    }
    Write-Step 'Done. Start the game as always. F5 switches the mood filter off and on, F9 opens its settings.'
    Write-Host "Your old files are in $backup. To remove the faithful mood, run Uninstall.cmd."
}

function Uninstall-Mood {
    $backup = Join-Path $Game $BackupName
    if (-not (Test-Path -LiteralPath (Join-Path $backup 'files.txt'))) { throw 'The faithful mood is not installed here.' }
    Assert-Game $Game @('GTAIV.exe')
    Restore-Game $backup
    Write-Step 'The faithful mood is removed, and your old files are back.'
}

try {
    if (-not $Game) { $Game = Find-Game }
    if (-not $Game) { $Game = Read-Host 'Folder of the game, the one with GTAIV.exe' }
    $Game = $Game.Trim('"').TrimEnd('\')
    Write-Host "Game: $Game"
    if ($Uninstall) { Uninstall-Mood } else { Install-Mood }
}
catch {
    Write-Host "`n$($_.Exception.Message)" -ForegroundColor Red
    Write-Verbose $_.ScriptStackTrace
    exit 1
}
