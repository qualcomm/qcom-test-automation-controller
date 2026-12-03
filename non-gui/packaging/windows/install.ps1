# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause

[CmdletBinding()]
param(
    [string] $InstallRoot = "$env:ProgramFiles\Qualcomm\QTAC-TACDev",
    [string] $DataRoot    = "$env:ProgramData\Qualcomm\QTAC",
    [switch] $NoElevate,   # skip UAC self-elevation (testing)
    [switch] $SkipDrivers  # skip FTDICheck driver install (testing)
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$appName    = 'QTAC-TACDev'
$appDisplay = 'Qualcomm QTAC TACDev SDK'
$publisher  = 'Qualcomm Technologies, Inc.'
$version = (Get-Content (Join-Path $root 'version.txt') -ErrorAction SilentlyContinue | Select-Object -First 1)
if (-not $version) { $version = '0.0.0' }

$logFile = Join-Path $env:TEMP 'QTAC-TACDev-install.log'
function Log($m) { try { Add-Content -LiteralPath $logFile -Value ("{0} [{1}] {2}" -f (Get-Date -Format 'HH:mm:ss'), $PID, $m) } catch {} }
trap { Log "FATAL: $($_.Exception.Message)"; throw }
Log "start root=[$root] NoElevate=$NoElevate SkipDrivers=$SkipDrivers cmd=[$($MyInvocation.Line)]"

function Test-Admin {
    $id = [Security.Principal.WindowsIdentity]::GetCurrent()
    (New-Object Security.Principal.WindowsPrincipal $id).IsInRole(
        [Security.Principal.WindowsBuiltinRole]::Administrator)
}

function Test-FtdiDriversPresent {
    $pnpOut = (& pnputil /enum-drivers 2>&1) | ForEach-Object { "$_" }
    [bool]($pnpOut | Select-String -Pattern 'ftdibus|ftdiport' -Quiet)
}

function Save-FtdiDriverManifest {
    param([string] $ManifestPath)
    $pnpOut = (& pnputil /enum-drivers 2>&1) | ForEach-Object { "$_" }
    $ftdiInfs   = @('ftdibus.inf', 'ftdiport.inf')
    $currentOem = $null
    $found      = @()
    foreach ($line in $pnpOut) {
        if ($line -match 'Published Name\s*:\s*(oem\d+\.inf)') {
            $currentOem = $Matches[1]
        } elseif ($line -match 'Original Name\s*:\s*(\S+\.inf)') {
            $origName = $Matches[1].Trim()
            if ($ftdiInfs -contains $origName -and $currentOem) {
                $found += $currentOem
                $currentOem = $null
            }
        }
    }
    if ($found.Count -gt 0) {
        $found | Set-Content -LiteralPath $ManifestPath
        Log "saved FTDI driver manifest ($($found -join ', ')) -> $ManifestPath"
    } else {
        Log "no FTDI oem.inf entries found to save into manifest"
    }
}

if (-not $NoElevate -and -not (Test-Admin)) {
    $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"",
                 '-InstallRoot', "`"$InstallRoot`"", '-DataRoot', "`"$DataRoot`"")
    if ($SkipDrivers) { $argList += '-SkipDrivers' }
    Start-Process -FilePath 'powershell.exe' -ArgumentList $argList -Verb RunAs -Wait
    exit $LASTEXITCODE
}

$arpKey = "HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\$appName"
if ((Test-Path $arpKey) -or (Test-Path $InstallRoot)) {
    Write-Host "Existing $appDisplay installation detected - removing it first..."
    Log "existing install detected - uninstalling before install"

    foreach ($p in @('taccl', 'FTDICheck', 'update-device-list')) {
        Get-Process -Name $p -ErrorAction SilentlyContinue | ForEach-Object {
            Log "stopping running process $($_.Name) (pid $($_.Id))"
            Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
        }
    }
    Start-Sleep -Milliseconds 500

    $uninstallScript = Join-Path $root 'uninstall.ps1'
    if (Test-Path $uninstallScript) {
        & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $uninstallScript `
            -InstallRoot $InstallRoot -DataRoot $DataRoot -NoElevate
        Log "previous-install uninstall.ps1 exit code: $LASTEXITCODE"
    } else {
        Log "WARNING: uninstall.ps1 not found - skipping pre-install cleanup"
    }
}

function Copy-Tree($from, $to) {
    if (-not (Test-Path $from)) { return }
    New-Item -ItemType Directory -Force -Path $to | Out-Null
    Copy-Item -Path (Join-Path $from '*') -Destination $to -Recurse -Force
}

$src = $root
$zip = Join-Path $root 'payload.zip'
if (Test-Path $zip) {
    $src = Join-Path $root '_payload'
    Remove-Item $src -Recurse -Force -ErrorAction SilentlyContinue
    Log "expanding payload.zip -> $src"
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::ExtractToDirectory($zip, $src)
}

Write-Host "Installing $appDisplay $version"
Write-Host "  Program files : $InstallRoot"
Write-Host "  Shared data   : $DataRoot"

# 1. Application binaries (TACDev.dll, taccl.exe, FTDICheck.exe, update-device-list.exe, ftd2xx.dll)
Copy-Tree (Join-Path $src 'app') $InstallRoot

# 2. Import library
Copy-Tree (Join-Path $src 'lib') (Join-Path $InstallRoot 'lib')

# 3. Shared, machine-wide data
Copy-Tree (Join-Path $src 'configurations') (Join-Path $DataRoot 'configurations')
Copy-Tree (Join-Path $src 'FTDI')           (Join-Path $DataRoot 'FTDI')

# 4. C++ integrator headers
Copy-Tree (Join-Path $src 'interfaces') (Join-Path $DataRoot 'interfaces')
Log "interfaces copied to $(Join-Path $DataRoot 'interfaces')"

# 5. Bundle the uninstaller alongside the app
Copy-Item (Join-Path $root 'uninstall.ps1') $InstallRoot -Force
Copy-Item (Join-Path $root 'uninstall.exe') $InstallRoot -Force -ErrorAction SilentlyContinue
Copy-Item (Join-Path $root 'version.txt')   $InstallRoot -Force -ErrorAction SilentlyContinue

# 6. Add/Remove Programs entry
$uninstallExe = Join-Path $InstallRoot 'uninstall.exe'
$uninstallCmd = if (Test-Path $uninstallExe) { "`"$uninstallExe`"" } `
                else { "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$InstallRoot\uninstall.ps1`"" }
$key = "HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\$appName"
New-Item -Path $key -Force | Out-Null
Set-ItemProperty $key DisplayName     $appDisplay
Set-ItemProperty $key DisplayVersion  $version
Set-ItemProperty $key Publisher       $publisher
Set-ItemProperty $key InstallLocation $InstallRoot
Set-ItemProperty $key UninstallString $uninstallCmd
Set-ItemProperty $key NoModify 1 -Type DWord
Set-ItemProperty $key NoRepair 1 -Type DWord

# 7. FTDI driver
if (-not $SkipDrivers) {
    $ftdiCheck = Join-Path $InstallRoot 'FTDICheck.exe'
    if (Test-Path $ftdiCheck) {
        Write-Host 'Installing/verifying FTDI driver...'
        Log "running FTDICheck: $ftdiCheck"
        & $ftdiCheck
        $ftdiExitCode = $LASTEXITCODE
        Log "FTDICheck exit code: $ftdiExitCode"
        if ($ftdiExitCode -ne 0) {
            Write-Warning "FTDICheck exited with code $ftdiExitCode - falling back to direct pnputil install"
        }
    } else {
        Write-Warning 'FTDICheck.exe not found; skipping FTDI driver step.'
        Log "FTDICheck.exe not found at $ftdiCheck"
    }

    if (-not (Test-FtdiDriversPresent)) {
        Write-Host 'FTDI drivers not found in driver store - installing via pnputil directly...'
        Log "FTDI drivers absent - running pnputil fallback"
        $ftdiInfDir = Join-Path $DataRoot 'FTDI'
        $infPaths = @(
            (Join-Path $ftdiInfDir 'arm\ARM64\Release\FTDIBUS.inf'),
            (Join-Path $ftdiInfDir 'arm\ARM64\Release\FTDIPORT.inf'),
            (Join-Path $ftdiInfDir 'x64\ftdibus.inf'),
            (Join-Path $ftdiInfDir 'x64\ftdiport.inf')
        )
        foreach ($inf in $infPaths) {
            if (Test-Path $inf) {
                Write-Host "  Installing $inf ..."
                (& pnputil /add-driver $inf /install 2>&1) | ForEach-Object { Log "  pnputil: $_" }
                Log "  pnputil exit: $LASTEXITCODE"
            }
        }
        if (Test-FtdiDriversPresent) {
            Write-Host 'FTDI drivers installed successfully via pnputil.'
        } else {
            Write-Warning 'FTDI driver installation failed. Run FTDICheck.exe manually from an elevated prompt.'
        }
    } else {
        Log "FTDI drivers confirmed present in driver store"
    }

    Save-FtdiDriverManifest -ManifestPath (Join-Path $InstallRoot 'ftdi-drivers.txt')
}

Write-Host "$appDisplay $version installed."
