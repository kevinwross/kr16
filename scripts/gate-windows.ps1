<#
.SYNOPSIS
    The kr16 gate: configure, build and test on this host.

.DESCRIPTION
    One shape across the machines, so the family gate can call any of them with
    the same arguments: -Preset selects the tree, -Krc and -Krld point at a
    toolchain when the rows that need one should run, and -SkipTests builds
    without running the suite.

    The row count is asserted. A suite that registers fewer rows still reports
    success, and a smaller suite is exactly the failure this catches.

.EXAMPLE
    ./scripts/gate-windows.ps1
    ./scripts/gate-windows.ps1 -Preset windows-ninja-debug -Krc C:\krc.exe -Krld C:\krld.exe
#>
[CmdletBinding()]
param(
    [string]$Preset = 'windows-ninja-debug',
    [string]$Krc = '',
    [string]$Krld = '',
    [string]$KrcPrefix = '',
    [switch]$SkipTests
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

# The gate must not depend on the caller's shell having a developer environment:
# resolve the Microsoft C++ toolchain itself, as the other family gates do.
function Initialize-Msvc {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) {
        throw "vswhere.exe not found at $vswhere; the Visual Studio installer index is missing"
    }
    $installation = & $vswhere -latest -products * `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath
    if (-not $installation) {
        throw 'No Visual Studio installation with the C++ workload was found'
    }
    $vcvars = Join-Path $installation 'VC\Auxiliary\Build\vcvarsall.bat'
    if (-not (Test-Path $vcvars)) {
        throw "vcvarsall.bat not found at $vcvars"
    }
    $environment = & cmd.exe /d /s /c "`"$vcvars`" x64 >nul 2>&1 && set"
    foreach ($line in $environment) {
        if ($line -match '^([^=]+)=(.*)$') {
            Set-Item -Path "Env:$($matches[1])" -Value $matches[2]
        }
    }
    if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        throw 'cl.exe is not on PATH after vcvarsall x64'
    }
    $clVersion = (& cmd.exe /d /c 'cl.exe 2>&1' | Select-Object -First 1)
    Write-Output "toolchain: $clVersion"
}

# The row counts this gate expects, per preset. A preset that is not listed is
# configured and built but its count is only printed, because a number nobody
# measured is worse than no assertion.
$expected = @{
    'windows-ninja-debug' = 68
}

$doctor = Join-Path $root 'scripts/doctor.ps1'
if (Test-Path $doctor) {
    & pwsh -NoProfile -File $doctor -Repo kr16
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Initialize-Msvc

# The package prefix: this tree includes krc/listing.h in both toolchain modes, so a
# configure needs the installed headers even when it links nothing from the package.
if (-not $KrcPrefix) {
    if ($env:KRG_KRC) { $KrcPrefix = Split-Path -Parent (Split-Path -Parent $env:KRG_KRC) }
}
if (-not $KrcPrefix) {
    $familyPrefix = Join-Path (Split-Path -Parent $root) 'build/family-prefix'
    if (Test-Path $familyPrefix) { $KrcPrefix = $familyPrefix }
}

$arguments = @('--preset', $Preset)
if ($KrcPrefix) { $arguments += "-DKR16_KRC_PREFIX=$KrcPrefix" }
if ($Krc) { $arguments += "-DKRG_KRC=$Krc" }
if ($Krld) { $arguments += "-DKRG_KRLD=$Krld" }

cmake @arguments
if ($LASTEXITCODE -ne 0) { throw "configure failed for $Preset" }
cmake --build --preset $Preset
if ($LASTEXITCODE -ne 0) { throw "build failed for $Preset" }

if ($expected.ContainsKey($Preset)) {
    $count = (ctest --preset $Preset -N 2>&1 | Select-String -Pattern 'Total Tests: (\d+)' | Select-Object -First 1)
    $rows = if ($count) { $count.Matches.Groups[1].Value } else { '0' }
    if ("$rows" -ne "$($expected[$Preset])") {
        throw "$Preset registered $rows rows, expected $($expected[$Preset]); a missing row reports success"
    }
    Write-Output "rows registered: $rows"
}

if (-not $SkipTests) {
    ctest --preset $Preset -j ([Environment]::ProcessorCount) --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "tests failed for $Preset" }
}

Write-Output "GATE KR16: PASS ($Preset)"
