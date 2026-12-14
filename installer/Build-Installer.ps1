# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
<#
.SYNOPSIS
Compiles a staged Amiga Boing Win64 payload into an Inno Setup installer.
.DESCRIPTION
Pass the exact source version and compiler runtime requirement for the staged payload.
Uses the fixed project publisher. An explicit identity file supports historical builds.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PayloadDir,
    [Parameter(Mandatory)][string]$OutputDir,
    [Parameter(Mandatory)][string]$Version,
    [string]$MinimumVCRuntime = '14.51.36247.0',
    [string]$IdentityFile,
    [string]$LicenseFile,
    [string]$ISCC,
    [string]$SignCommand
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$identifier = '[0-9A-Za-z-]+'
$semver = "^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:-($identifier(?:\.$identifier)*))?(?:\+$identifier(?:\.$identifier)*)?$"
if ($Version -cnotmatch $semver) {
    throw "Invalid Semantic Version: $Version"
}
$parts = @($Matches[1], $Matches[2], $Matches[3])
if ($Matches.ContainsKey(4) -and ($Matches[4].Split('.') -cmatch '^0[0-9]+$')) {
    throw "Numeric prerelease identifiers cannot have leading zeros: $Version"
}
foreach ($part in $parts) {
    [uint16]$number = 0
    if (-not [uint16]::TryParse($part, [ref]$number)) {
        throw "Version components must fit in a Windows version resource: $Version"
    }
}
$resourceVersion = ($parts -join '.') + '.0'
if ($MinimumVCRuntime -notmatch '^14\.[0-9]+\.[0-9]+(?:\.[0-9]+)?$') {
    throw "Expected the x64 MSVC v14 toolset version: $MinimumVCRuntime"
}
$runtimeVersion = [version]$MinimumVCRuntime
if ($runtimeVersion.Revision -lt 0) {
    $runtimeVersion = [version]($runtimeVersion.ToString() + '.0')
}

# Verify physical inputs before following any directory in the staged payload.
function Get-PhysicalItem {
    param([string]$Path)

    $item = Get-Item -LiteralPath $Path -Force
    if (($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
        throw "Reparse points are not accepted in the installer inputs: $Path"
    }
    return $item
}

function Get-PayloadFiles {
    param([IO.DirectoryInfo]$Directory)

    foreach ($child in Get-ChildItem -LiteralPath $Directory.FullName -Force) {
        $item = Get-PhysicalItem -Path $child.FullName
        if ($item.PSIsContainer) {
            Get-PayloadFiles -Directory $item
        } else {
            $item
        }
    }
}

function ConvertTo-InnoString {
    param([string]$Value)

    if ($Value -match '[\r\n\x00"]') {
        throw 'Build inputs cannot contain quotes, NUL, or newlines.'
    }
    return '"' + $Value + '"'
}

$identity = @{
    ETC_ORGANIZATION_NAME = 'Edward Teach Computing'
    ETC_COPYRIGHT_NOTICE = 'Copyright ' + [char]0x00A9 + ' 2026 Edward Teach Computing. All rights reserved.'
}
if ($IdentityFile) {
    $identity = Get-Content -LiteralPath $IdentityFile -Raw -Encoding UTF8 | ConvertFrom-Json
}
if ([string]::IsNullOrWhiteSpace($identity.ETC_ORGANIZATION_NAME) -or
    [string]::IsNullOrWhiteSpace($identity.ETC_COPYRIGHT_NOTICE)) {
    throw 'The identity JSON must provide ETC_ORGANIZATION_NAME and ETC_COPYRIGHT_NOTICE.'
}
if ($identity.ETC_ORGANIZATION_NAME -match '[\\/:*?"<>|\x00-\x1f{}]' -or
    $identity.ETC_ORGANIZATION_NAME -match '[ .]$') {
    throw 'The organization name must be a valid Windows directory name.'
}

$payload = Get-PhysicalItem -Path $PayloadDir
$launcher = Join-Path $payload.FullName 'Demo_Amiga_Boing.exe'
$shipping = Join-Path $payload.FullName 'Demo_Amiga_Boing/Binaries/Win64/Demo_Amiga_Boing-Win64-Shipping.exe'
if (-not $payload.PSIsContainer -or -not (Test-Path -LiteralPath $launcher -PathType Leaf) -or
    -not (Test-Path -LiteralPath $shipping -PathType Leaf) -or
    -not (Test-Path -LiteralPath (Join-Path $payload.FullName 'Engine') -PathType Container)) {
    throw 'The payload must contain the Windows launcher, project Shipping executable, and Engine directory.'
}

$files = foreach ($item in Get-ChildItem -LiteralPath $payload.FullName -Force) {
    $item = Get-PhysicalItem -Path $item.FullName
    if ($item.PSIsContainer -and $item.Name -in @('Demo_Amiga_Boing', 'Engine', 'docs', 'ThirdPartyLicenses')) {
        Get-PayloadFiles -Directory $item
    } elseif (-not $item.PSIsContainer -and
        ($item.Name -eq 'Demo_Amiga_Boing.exe' -or $item.Extension -in @('.md', '.txt', '.rtf', '.json'))) {
        $item
    } else {
        throw "Unexpected staged item: $($item.FullName)"
    }
}
$files = @($files | Sort-Object FullName)
$manifestPath = Join-Path $payload.FullName 'RELEASE_MANIFEST.json'
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    $manifest = Get-Content -LiteralPath $manifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($manifest.version -cne $Version) {
        throw "The staged release manifest version '$($manifest.version)' does not match '$Version'."
    }
}
$relativePaths = foreach ($file in $files) {
    $relative = $file.FullName.Substring($payload.FullName.TrimEnd('\').Length + 1)
    if ($relative -match '(^|\\)(Saved|Intermediate|DerivedDataCache|MCPTests|\.git)(\\|$)' -or
        $relative -match '[{}\x00-\x1f]' -or $file.Extension -in @('.pdb', '.dmp', '.log') -or
        $relative -eq 'boing-installer-files.txt') {
        throw "Unexpected installer payload file: $relative"
    }
    $relative
}

if (-not $ISCC) {
    $installedCompilers = @(
        (Join-Path $env:LOCALAPPDATA 'Programs/Inno Setup 6/ISCC.exe'),
        (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6/ISCC.exe')
    )
    $ISCC = $installedCompilers | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
    if (-not $ISCC) {
        $command = Get-Command -Name 'ISCC.exe' -ErrorAction SilentlyContinue
        if ($command) {
            $ISCC = $command.Source
        } else {
            throw 'Inno Setup 6 is required. Pass its ISCC.exe path with -ISCC.'
        }
    }
}
$ISCC = (Get-PhysicalItem -Path $ISCC).FullName

$output = New-Item -ItemType Directory -Path $OutputDir -Force
$baseName = "Amiga-Boing-v$Version-Win64-Setup"
$artifact = Join-Path $output.FullName "$baseName.exe"
if (Test-Path -LiteralPath $artifact) {
    throw "The installer already exists: $artifact"
}

$workspace = Join-Path $output.FullName (".boing-installer-" + [guid]::NewGuid())
$utf8Bom = New-Object System.Text.UTF8Encoding($true)
New-Item -ItemType Directory -Path $workspace | Out-Null
try {
    $inventory = Join-Path $workspace 'boing-installer-files.txt'
    [IO.File]::WriteAllLines($inventory, [string[]]$relativePaths, $utf8Bom)
    $entries = for ($index = 0; $index -lt $files.Count; $index++) {
        $file = $files[$index]
        $parent = Split-Path $relativePaths[$index] -Parent
        $dest = '{app}'
        if ($parent) {
            $dest += '\' + $parent
        }
        'Source: {0}; DestDir: {1}; Flags: ignoreversion' -f
            (ConvertTo-InnoString $file.FullName), (ConvertTo-InnoString $dest)
    }
    $entriesFile = Join-Path $workspace 'payload.iss'
    [IO.File]::WriteAllLines($entriesFile, [string[]]$entries, $utf8Bom)

    $definitions = [ordered]@{
        Publisher = $identity.ETC_ORGANIZATION_NAME
        CopyrightNotice = $identity.ETC_COPYRIGHT_NOTICE
        AppSemVer = $Version
        WindowsVersion = $resourceVersion
        RuntimeVersion = $runtimeVersion.ToString()
        OutputDirectory = $workspace
        InstallerBaseName = $baseName
        FileEntries = $entriesFile
        InventorySource = $inventory
    }
    if ($LicenseFile) {
        $license = Get-PhysicalItem -Path $LicenseFile
        if ($license.PSIsContainer -or $license.Extension -notin @('.txt', '.rtf')) {
            throw 'LicenseFile must be an approved .txt or .rtf file.'
        }
        $definitions.LicenseSource = $license.FullName
    }

    $arguments = @()
    if ($SignCommand) {
        if (-not $SignCommand.Contains('$f') -or $SignCommand -match '[\r\n"]') {
            throw 'SignCommand must contain $f and use $q for embedded quotes.'
        }
        $definitions.UseSigning = 'yes'
        $arguments += "/SBoingAuthenticode=$SignCommand"
    }
    $compilerInput = Join-Path $workspace 'Amiga-Boing.iss'
    $header = foreach ($entry in $definitions.GetEnumerator()) {
        '#define {0} {1}' -f $entry.Key, (ConvertTo-InnoString $entry.Value)
    }
    $template = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Amiga-Boing.iss') -Raw -Encoding UTF8
    [IO.File]::WriteAllText($compilerInput, (($header -join "`r`n") + "`r`n" + $template), $utf8Bom)

    & $ISCC @arguments $compilerInput | Out-Host
    if ($LASTEXITCODE -ne 0) {
        throw "Inno Setup compiler exited with code $LASTEXITCODE."
    }
    $candidate = Join-Path $workspace "$baseName.exe"
    if (-not (Test-Path -LiteralPath $candidate -PathType Leaf)) {
        throw 'Inno Setup did not produce the expected installer.'
    }
    [IO.File]::Move($candidate, $artifact)
    Get-Item -LiteralPath $artifact
} finally {
    $resolvedWorkspace = (Resolve-Path -LiteralPath $workspace).ProviderPath
    if ([IO.Path]::GetDirectoryName($resolvedWorkspace).TrimEnd('\') -eq $output.FullName.TrimEnd('\') -and
        [IO.Path]::GetFileName($resolvedWorkspace) -match '^\.boing-installer-[a-f0-9-]{36}$') {
        Remove-Item -LiteralPath $resolvedWorkspace -Recurse -Force
    }
}
