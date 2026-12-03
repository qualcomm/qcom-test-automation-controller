# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

[CmdletBinding()]
param(
    [string] $SourceRoot,        # repo root        (defaults to 3 levels above this script)
    [string] $NonGuiRoot,        # non-gui/ dir     (defaults to 2 levels above this script)
    [string] $BinDir,            # built bin dir    (defaults to non-gui/__Builds/{arch}/Release/bin)
    [string] $LibDir,            # built lib dir    (defaults to non-gui/__Builds/{arch}/Release/lib)
    [string] $SevenZipDir,
    [string] $OutDir,            # installer output (defaults to non-gui/__Builds/installer)
    [string] $Version,
    [switch] $MockPayload
)

$ErrorActionPreference = 'Stop'

$Arch = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }

$here = $PSScriptRoot
if (-not $here) { $here = Split-Path -Parent $MyInvocation.MyCommand.Path }
if (-not $NonGuiRoot) { $NonGuiRoot = (Resolve-Path (Join-Path $here '..\..')).Path }
if (-not $SourceRoot) { $SourceRoot = (Resolve-Path (Join-Path $here '..\..\..')).Path }
if (-not $OutDir)     { $OutDir     = Join-Path $NonGuiRoot '__Builds\installer' }

$winTarget   = if ($Arch -eq 'arm64') { 'ARM64' } else { 'x64' }
if (-not $BinDir) { $BinDir = Join-Path $NonGuiRoot "__Builds\$winTarget\Release\bin" }
if (-not $LibDir) { $LibDir = Join-Path $NonGuiRoot "__Builds\$winTarget\Release\lib" }
$ftdiZipGlob = if ($Arch -eq 'arm64') { 'CDM-*ARM64*.zip' } else { 'CDM-v2*WHQL-Certified.zip' }
$ftdiDest    = if ($Arch -eq 'arm64') { 'FTDI\arm' } else { 'FTDI\x64' }

function Find-Tool($fileNames, $extraDirs) {
    foreach ($n in $fileNames) {
        $cmd = Get-Command $n -ErrorAction SilentlyContinue
        if ($cmd) { return $cmd.Source }
    }
    foreach ($d in $extraDirs) {
        foreach ($n in $fileNames) {
            $p = Join-Path $d $n
            if (Test-Path $p) { return $p }
        }
    }
    return $null
}

function Build-IExpressSed {
    param(
        [Parameter(Mandatory)] [string]   $TargetName,
        [Parameter(Mandatory)] [string]   $FriendlyName,
        [Parameter(Mandatory)] [string]   $AppLaunched,
        [string]                          $InstallPrompt = '',
        [string]                          $FinishMessage = '',
        [Parameter(Mandatory)] [string[]] $Files,
        [Parameter(Mandatory)] [string]   $PkgDir
    )
    $lines = @(
        '[Version]', 'Class=IEXPRESS', 'SEDVersion=3',
        '[Options]', 'PackagePurpose=InstallApp', 'ShowInstallProgramWindow=0', 'HideExtractAnimation=1',
        'UseLongFileName=1', 'InsideCompressed=0', 'CAB_FixedSize=0', 'CAB_ResvCodeSigning=0', 'RebootMode=N',
        'TargetName=%TargetName%', 'FriendlyName=%FriendlyName%', 'AppLaunched=%AppLaunched%',
        'PostInstallCmd=%PostInstallCmd%', 'InstallPrompt=%InstallPrompt%', 'FinishMessage=%FinishMessage%',
        'DisplayLicense=%DisplayLicense%', 'SourceFiles=SourceFiles',
        '[Strings]',
        "TargetName=$TargetName",
        "FriendlyName=$FriendlyName",
        "AppLaunched=$AppLaunched",
        'PostInstallCmd=<None>',
        "InstallPrompt=$InstallPrompt",
        "FinishMessage=$FinishMessage",
        'DisplayLicense='
    )
    for ($i = 0; $i -lt $Files.Count; $i++) { $lines += "FILE$i=`"$($Files[$i])`"" }
    $lines += '[SourceFiles]'
    $lines += "SourceFiles0=$PkgDir\"
    $lines += '[SourceFiles0]'
    for ($i = 0; $i -lt $Files.Count; $i++) { $lines += "%FILE$i%=" }
    return $lines
}

$szDirs = @()
if ($SevenZipDir) { $szDirs += $SevenZipDir }
$szDirs += @("$env:ProgramFiles\7-Zip", "${env:ProgramFiles(x86)}\7-Zip")
$sevenZip = Find-Tool @('7z.exe') $szDirs
if (-not $sevenZip) { throw "7z.exe not found. Install 7-Zip (winget install 7zip.7zip) or pass -SevenZipDir." }
$iexpress = Join-Path $env:WinDir 'System32\iexpress.exe'
if (-not (Test-Path $iexpress)) { throw "iexpress.exe not found at $iexpress." }

if (-not $Version) {
    $vcPath = Join-Path $SourceRoot 'src\libraries\qcommon-console\version.cmake'
    $vc = Get-Content $vcPath -Raw -ErrorAction SilentlyContinue
    if ($vc -match 'QTAC_VERSION\s+"([^"]+)"') { $Version = $Matches[1] } else { $Version = '0.0.0' }
}

Write-Host "Building QTAC-nogui installer: arch=$Arch version=$Version"
Write-Host "  7-Zip    : $sevenZip"
Write-Host "  IExpress : $iexpress"

$pkg  = Join-Path $OutDir "pkg-$Arch-nogui"
$data = Join-Path $pkg '_data'
Remove-Item $pkg -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path (Join-Path $data 'app') | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $data 'lib') | Out-Null

if ($MockPayload) {
    Set-Content (Join-Path $data 'app\TACDev.dll')           'placeholder'
    Set-Content (Join-Path $data 'app\taccl.exe')            'placeholder'
    Set-Content (Join-Path $data 'app\FTDICheck.exe')        'placeholder'
    Set-Content (Join-Path $data 'app\update-device-list.exe') 'placeholder'
    Set-Content (Join-Path $data 'lib\TACDev.lib')           'placeholder'
} else {
    if (-not (Test-Path $BinDir)) {
        throw "Build output not found: $BinDir. Run build_nongui.bat first."
    }
    Get-ChildItem (Join-Path $BinDir '*') |
        Where-Object { $_.Name -notlike 'test_*' } |
        Copy-Item -Destination (Join-Path $data 'app') -Recurse -Force
    if (Test-Path (Join-Path $LibDir 'TACDev.lib')) {
        Copy-Item (Join-Path $LibDir 'TACDev.lib') (Join-Path $data 'lib') -Force
    } else {
        Write-Warning "TACDev.lib not found at $LibDir\TACDev.lib; import library will be absent."
    }
}

Copy-Item (Join-Path $SourceRoot 'configurations') (Join-Path $data 'configurations') -Recurse -Force

$cppHeaderSrc = Join-Path $SourceRoot 'interfaces\C++\TACDev'
if (Test-Path $cppHeaderSrc) {
    $cppHeaderDest = Join-Path $data 'interfaces\C++\TACDev'
    New-Item -ItemType Directory -Force -Path $cppHeaderDest | Out-Null
    Copy-Item (Join-Path $cppHeaderSrc '*.h') $cppHeaderDest -Force
} else {
    Write-Warning "No interfaces\C++\TACDev directory found; C++ headers will be absent."
}

$ftdiZip = Get-ChildItem (Join-Path $SourceRoot 'third-party') -Filter $ftdiZipGlob -ErrorAction SilentlyContinue |
    Select-Object -First 1
if ($ftdiZip) {
    $dest = Join-Path $data $ftdiDest
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    & $sevenZip x $ftdiZip.FullName "-o$dest" -y | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Extracting FTDI archive failed." }
} else {
    Write-Warning "No FTDI archive ($ftdiZipGlob) in third-party\; driver files will be absent."
}

$zip = Join-Path $pkg 'payload.zip'
Push-Location $data
try {
    & $sevenZip a -tzip -mx=7 $zip '*' | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "payload.zip creation failed." }
} finally { Pop-Location }
Remove-Item $data -Recurse -Force -ErrorAction SilentlyContinue

Copy-Item (Join-Path $here 'install.ps1')   $pkg -Force
Copy-Item (Join-Path $here 'uninstall.ps1') $pkg -Force
Set-Content (Join-Path $pkg 'version.txt') $Version -NoNewline

$uninstallExe = Join-Path $pkg 'uninstall.exe'
$uninstallSed = Join-Path $OutDir "QTAC-nogui-Uninstall-$Arch.sed"
Remove-Item $uninstallExe -Force -ErrorAction SilentlyContinue

$uninstallSedLines = Build-IExpressSed `
    -TargetName $uninstallExe `
    -FriendlyName 'Qualcomm QTAC TACDev SDK Uninstaller' `
    -AppLaunched 'cmd.exe /c powershell.exe -NoProfile -ExecutionPolicy Bypass -File uninstall.ps1' `
    -InstallPrompt 'Before uninstalling, disconnect all USB devices from this computer, then click OK.' `
    -FinishMessage 'Qualcomm QTAC TACDev SDK has been uninstalled.' `
    -Files @('uninstall.ps1') `
    -PkgDir $pkg
[IO.File]::WriteAllText($uninstallSed, ($uninstallSedLines -join "`r`n") + "`r`n", (New-Object System.Text.ASCIIEncoding))
& $iexpress /N $uninstallSed | Out-Null
if (-not (Test-Path $uninstallExe)) { throw "IExpress did not produce $uninstallExe." }
Write-Host "  uninstall.exe : $uninstallExe"

$setup = Join-Path $OutDir "QTAC-windows-$Arch-nogui.exe"
Remove-Item $setup -Force -ErrorAction SilentlyContinue
$sed = Join-Path $OutDir "QTAC-$Arch-nogui.sed"
$sedLines = Build-IExpressSed `
    -TargetName $setup `
    -FriendlyName 'Qualcomm QTAC TACDev SDK' `
    -AppLaunched 'powershell.exe -NoProfile -ExecutionPolicy Bypass -File install.ps1' `
    -Files @('install.ps1', 'uninstall.ps1', 'version.txt', 'payload.zip', 'uninstall.exe') `
    -PkgDir $pkg
[IO.File]::WriteAllText($sed, ($sedLines -join "`r`n") + "`r`n", (New-Object System.Text.ASCIIEncoding))

& $iexpress /N $sed | Out-Null
if (-not (Test-Path $setup)) { throw "IExpress did not produce $setup." }

Write-Host ""
Write-Host "Installer created: $setup"
Write-Host ("  size: {0:N1} MB" -f ((Get-Item $setup).Length / 1MB))
