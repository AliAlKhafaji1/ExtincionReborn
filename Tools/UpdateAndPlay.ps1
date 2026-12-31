# Run from the GitHub checkout. Only explicitly listed Source files can be copied.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$Repo = Split-Path -Parent $PSScriptRoot
$SourceRoot = Join-Path $Repo 'ExtinctionReborn'
$Utf8 = New-Object System.Text.UTF8Encoding($false, $true)

function Get-BlobHash([byte[]] $Bytes) {
    $Header = [Text.Encoding]::ASCII.GetBytes("blob $($Bytes.Length)" + [char]0)
    $Hash = [Security.Cryptography.SHA1]::Create()
    try {
        $Data = [byte[]]($Header + $Bytes)
        return ([BitConverter]::ToString($Hash.ComputeHash($Data))).Replace('-', '').ToLowerInvariant()
    } finally { $Hash.Dispose() }
}

function Get-SourceInfo([string] $File) {
    $Raw = [IO.File]::ReadAllBytes($File)
    $Text = $Utf8.GetString($Raw).TrimStart([char]0xFEFF)
    $Lf = $Text.Replace([string][char]13 + [char]10, [string][char]10)
    $CrLf = $Lf.Replace([string][char]10, [string][char]13 + [char]10)
    return [PSCustomObject]@{
        Normal = (Get-BlobHash ($Utf8.GetBytes($Lf)))
        Candidates = @((Get-BlobHash $Raw), (Get-BlobHash ($Utf8.GetBytes($Lf))), (Get-BlobHash ($Utf8.GetBytes($CrLf))))
    }
}

function Assert-EditorClosed {
    if (Get-Process -Name UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue) {
        throw 'Unreal Editor is running. Save your work and close it yourself, then run this script again.'
    }
}

try {
    Assert-EditorClosed
    $Manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UpdateManifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($Manifest.schema -ne 1) { throw 'Unknown update manifest format.' }

    $Default = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'ChatGPT\ExtinctionReborn\Development'
    Write-Host 'Select the actual Unreal project folder (prefer the separate Development copy).'
    Write-Host "Suggested location: $Default"
    $Entered = Read-Host 'Project folder (Enter for suggested location)'
    if ([string]::IsNullOrWhiteSpace($Entered)) { $Entered = $Default }
    $Target = (Resolve-Path -LiteralPath $Entered.Trim('"')).ProviderPath
    $Project = Join-Path $Target 'ExtinctionReborn.uproject'
    if (!(Test-Path -LiteralPath $Project -PathType Leaf) -or !(Test-Path -LiteralPath (Join-Path $Target 'Content') -PathType Container)) {
        throw 'Select the real Unreal project folder with ExtinctionReborn.uproject and Content.'
    }
    if ($Target.TrimEnd('\') -ieq (Resolve-Path -LiteralPath $SourceRoot).ProviderPath.TrimEnd('\')) {
        throw 'Select a separate Development or original project, not the GitHub checkout.'
    }
    $ProjectInfo = Get-Content -LiteralPath $Project -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($ProjectInfo.EngineAssociation -ne '5.8') { throw 'The target project is not associated with Unreal Engine 5.8.' }

    $DefaultEngine = 'C:\Program Files\Epic Games\UE_5.8'
    $EngineInput = Read-Host "Unreal Engine folder (Enter for $DefaultEngine)"
    if ([string]::IsNullOrWhiteSpace($EngineInput)) { $EngineInput = $DefaultEngine }
    $Engine = (Resolve-Path -LiteralPath $EngineInput.Trim('"')).ProviderPath
    $Build = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
    $Editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
    $Version = Get-Content -LiteralPath (Join-Path $Engine 'Engine\Build\Build.version') -Raw | ConvertFrom-Json
    if ($Version.MajorVersion -ne 5 -or $Version.MinorVersion -ne 8 -or !(Test-Path -LiteralPath $Build) -or !(Test-Path -LiteralPath $Editor)) {
        throw 'A complete Unreal Engine 5.8 installation is required.'
    }

    $Pending = @()
    $Seen = @{}
    foreach ($Entry in $Manifest.files) {
        $Relative = [string]$Entry.path
        if ($Relative -notmatch '\ASource/ExtinctionReborn/(?:[A-Za-z0-9_-]+/)*[A-Za-z0-9_.-]+\.(cpp|h|cs)\z' -or
            $Relative.Contains('..') -or $Seen.ContainsKey($Relative) -or $Entry.baseBlob -notmatch '\A[0-9a-f]{40}\z' -or $Entry.newBlob -notmatch '\A[0-9a-f]{40}\z') {
            throw "Unexpected or duplicate entry in update manifest: $Relative"
        }
        $Seen[$Relative] = $true
        $From = Join-Path $SourceRoot $Relative
        $To = Join-Path $Target $Relative
        if (!(Test-Path -LiteralPath $From -PathType Leaf) -or !(Test-Path -LiteralPath $To -PathType Leaf)) {
            throw "Missing source file. Nothing copied: $Relative"
        }
        $Incoming = Get-SourceInfo $From
        if ($Incoming.Candidates -notcontains $Entry.newBlob) {
            throw "Unexpected incoming file hash. Nothing copied: $Relative"
        }
        $Local = Get-SourceInfo $To
        if ($Incoming.Normal -eq $Local.Normal) { continue }
        if ($Local.Candidates -notcontains $Entry.baseBlob) {
            throw "Local changes detected. Nothing copied: $Relative. Reconcile this file before retrying."
        }
        $Pending += [PSCustomObject]@{ Relative = $Relative; From = $From; To = $To; Local = $Local.Normal; Incoming = $Incoming.Normal }
    }

    Write-Host ''
    Write-Host "Target: $Target"
    Write-Host "Engine: $Engine"
    Write-Host "Files to update: $($Pending.Count)"
    foreach ($Change in $Pending) { Write-Host "  $($Change.Relative)" }
    Write-Host 'Content, maps, existing config and personal savegames are not copied or deleted.'
    Write-Host 'The editor must stay closed during compilation.'
    if ((Read-Host 'Type BUILD to back up, apply, compile and open Unreal') -cne 'BUILD') {
        Write-Host 'Cancelled. No changes made.'
        exit 0
    }

    Assert-EditorClosed
    foreach ($Change in $Pending) {
        if ((Get-SourceInfo $Change.To).Normal -ne $Change.Local -or (Get-SourceInfo $Change.From).Normal -ne $Change.Incoming) {
            throw "A file changed during review. Nothing copied: $($Change.Relative)"
        }
    }

    if ($Pending.Count -gt 0) {
        $Backup = Join-Path $Target ('Saved\Backups\GitHubUpdate-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N'))
        foreach ($Change in $Pending) {
            $Copy = Join-Path $Backup $Change.Relative
            New-Item -ItemType Directory -Path (Split-Path -Parent $Copy) -Force | Out-Null
            Copy-Item -LiteralPath $Change.To -Destination $Copy
        }
        Write-Host "Source backup: $Backup"
        foreach ($Change in $Pending) {
            Copy-Item -LiteralPath $Change.From -Destination $Change.To -Force
            if ((Get-SourceInfo $Change.To).Normal -ne $Change.Incoming) { throw "Copy verification failed: $($Change.Relative)" }
        }
    }

    Assert-EditorClosed
    Write-Host 'Compiling ExtinctionRebornEditor...'
    & $Build ExtinctionRebornEditor Win64 Development "-Project=$Project" -WaitMutex
    if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE). Unreal was not opened. Source changes and backup are retained for diagnosis." }
    Write-Host 'Build succeeded. Opening Unreal; press Play yourself.'
    Start-Process -FilePath $Editor -ArgumentList ('"{0}"' -f $Project)
    exit 0
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
