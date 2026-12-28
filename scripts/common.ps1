Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$script:ScabRoot = Split-Path -Parent $PSScriptRoot
$script:ScabPlatform = 'windows-x86_64'
$script:ScabUpxVersion = '5.3.1'

function Invoke-ScabCommand {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed (exit $LASTEXITCODE)" }
}

function Use-ScabEnvironment {
    param([switch]$AllowMissingTools)
    if ([Environment]::OSVersion.Platform -ne 'Win32NT') { throw 'Use the .sh scripts on Linux/macOS.' }
    if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64') { throw 'Windows x64 is required.' }
    # Blood refuses caches inside a Git checkout, even in ignored directories.
    if (!$env:BLOOD_PKG_CACHE) { $env:BLOOD_PKG_CACHE = Join-Path $env:LOCALAPPDATA 'blood/cache/v1/pkgs' }
    $script:BloodReady = $false
    $script:Blood = Join-Path $script:ScabRoot '.tools\blood\bin\blood.exe'
    if (!(Test-Path -LiteralPath $script:Blood)) {
        $installed = Get-Command blood -ErrorAction SilentlyContinue
        if ($installed) { $script:Blood = $installed.Source }
        elseif (!$AllowMissingTools) { throw 'Blood is missing. Run scripts/setup.ps1 first.' }
    }
    $llvmBin = Join-Path $script:ScabRoot '.tools\llvm\bin'
    if (Test-Path -LiteralPath "$llvmBin\clang.exe") { $env:PATH = "$llvmBin;$env:PATH" }
    $candidate = Get-Command clang -ErrorAction SilentlyContinue
    $script:Clang = if ($env:BLOOD_CC) { $env:BLOOD_CC } elseif ($candidate) { $candidate.Source } else { $null }
    if ($script:Clang) { $env:BLOOD_CC = $script:Clang }
    elseif (!$AllowMissingTools) { throw 'Clang is missing. Run scripts/setup.ps1 first.' }

    # Reuse existing MSVC/SDK files without changing the installed toolchain.
    $vsRoots = @("${env:ProgramFiles}\Microsoft Visual Studio", "${env:ProgramFiles(x86)}\Microsoft Visual Studio")
    $msvc = @($vsRoots | Where-Object { Test-Path -LiteralPath $_ } | ForEach-Object {
        Get-ChildItem -Path "$_\*\*\VC\Tools\MSVC\*" -Directory -ErrorAction SilentlyContinue
    } | Sort-Object Name -Descending | Where-Object { Test-Path -LiteralPath "$($_.FullName)\lib\x64\msvcrt.lib" })
    $sdkRoot = "${env:ProgramFiles(x86)}\Windows Kits\10"
    $sdk = @(Get-ChildItem -LiteralPath "$sdkRoot\Lib" -Directory -ErrorAction SilentlyContinue |
        Sort-Object { [version]$_.Name } -Descending | Where-Object { Test-Path -LiteralPath "$($_.FullName)\um\x64\kernel32.lib" })
    if (!$msvc.Count -or !$sdk.Count) {
        throw 'MSVC x64 or the Windows SDK is missing. Install the C++ desktop tools and Windows SDK through Visual Studio Build Tools.'
    }
    $vc = $msvc[0].FullName
    $sdkVersion = $sdk[0].Name
    $env:INCLUDE = "$vc\include;$sdkRoot\Include\$sdkVersion\ucrt;$sdkRoot\Include\$sdkVersion\shared;$sdkRoot\Include\$sdkVersion\um;$sdkRoot\Include\$sdkVersion\winrt"
    $env:LIB = "$vc\lib\x64;$sdkRoot\Lib\$sdkVersion\ucrt\x64;$sdkRoot\Lib\$sdkVersion\um\x64"
    $env:PATH = "$sdkRoot\bin\$sdkVersion\x64;$vc\bin\Hostx64\x64;$env:PATH"
    if (Test-Path -LiteralPath $script:Blood) {
        $banner = & $script:Blood --version
        if ($LASTEXITCODE -eq 0 -and $banner -match '^blood 0\.0\.25\b') { $script:BloodReady = $true }
        elseif (!$AllowMissingTools) { throw "Blood 0.0.25 is required: $banner" }
    }
    if (!$script:BloodReady) { $script:Blood = Join-Path $script:ScabRoot '.tools\blood\bin\blood.exe' }
}

function Copy-ScabNotices {
    param([string]$Destination)
    $noticeDir = Join-Path $Destination 'licenses'
    New-Item -ItemType Directory -Force -Path $noticeDir | Out-Null
    Copy-Item -LiteralPath "$script:ScabRoot/THIRD_PARTY.md" -Destination $Destination
    Copy-Item -Path "$script:ScabRoot/docs/licenses/*" -Destination $noticeDir
}

function Assert-ScabGuiExecutable {
    param([string]$Path)
    $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($Path))
    try {
        $reader.BaseStream.Position = 0x3c
        $peOffset = $reader.ReadInt32()
        # The PE optional header stores Subsystem at byte 68 after its start.
        $reader.BaseStream.Position = $peOffset + 24 + 68
        $subsystem = $reader.ReadUInt16()
        if ($subsystem -ne 2) {
            throw "$Path uses PE subsystem $subsystem instead of Windows GUI (2); launching it would open a console window."
        }
    } finally { $reader.Dispose() }
}

function Find-ScabUpx {
    $local = Join-Path $script:ScabRoot ".tools/upx-$script:ScabUpxVersion-win64/upx.exe"
    $installed = Get-Command upx -ErrorAction SilentlyContinue
    $candidates = @($local)
    if ($installed) { $candidates += $installed.Source }
    foreach ($candidate in $candidates) {
        if (!(Test-Path -LiteralPath $candidate)) { continue }
        $banner = @(& $candidate --version)
        if ($LASTEXITCODE -eq 0 -and $banner.Count -gt 0 -and $banner[0] -eq "upx $script:ScabUpxVersion") {
            return $candidate
        }
    }
    return $null
}

function Compress-ScabExecutable {
    param([string]$Path, [string]$Upx, [string]$BuildDirectory)
    $unpackedDir = Join-Path $BuildDirectory 'unpacked'
    $packedDir = Join-Path $BuildDirectory 'packed'
    New-Item -ItemType Directory -Force -Path $unpackedDir,$packedDir | Out-Null
    $name = Split-Path -Leaf $Path
    $unpacked = Join-Path $unpackedDir $name
    $packed = Join-Path $packedDir $name
    Copy-Item -LiteralPath $Path -Destination $unpacked -Force
    $originalSize = (Get-Item -LiteralPath $unpacked).Length
    Invoke-ScabCommand $Upx @('--best','--strip-relocs=0','--no-progress','--force-overwrite','-o',$packed,$unpacked)
    Invoke-ScabCommand $Upx @('--test','--no-progress',$packed)
    Assert-ScabGuiExecutable $packed
    Copy-Item -LiteralPath $packed -Destination $Path -Force
    $packedSize = (Get-Item -LiteralPath $Path).Length
    Write-Host ([string]::Format([Globalization.CultureInfo]::GetCultureInfo('en-US'),
        'UPX: {0:N0} -> {1:N0} bytes ({2:P1} smaller)', $originalSize, $packedSize, (1 - $packedSize / $originalSize)))
}

function Prepare-ScabWorkspace {
    param([ValidateSet('fltk','blood-ui')][string]$Backend)
    # Blood 0.0.25 requires local dependencies to be workspace members. Two
    # generated workspaces preserve backend isolation without source duplication.
    $stage = Join-Path $script:ScabRoot "build\$script:ScabPlatform\$Backend\src"
    foreach ($relative in @('packages/editor-core', "apps/$Backend")) {
        $source = Join-Path $script:ScabRoot $relative
        $destination = Join-Path $stage $relative
        New-Item -ItemType Directory -Force -Path $destination | Out-Null
        # Drop removed source files from previous staging runs, keeping archives.
        Get-ChildItem -LiteralPath $destination -File -Recurse | Where-Object {
            $_.Extension -in @('.blood','.c','.cpp','.h') -or $_.Name -eq 'CMakeLists.txt'
        } | ForEach-Object {
            $tail = $_.FullName.Substring($destination.Length).TrimStart('\','/')
            if (!(Test-Path -LiteralPath (Join-Path $source $tail))) { Remove-Item -LiteralPath $_.FullName -Force }
        }
        Get-ChildItem -LiteralPath $source -File -Recurse | Where-Object {
            $_.Extension -in @('.blood','.c','.cpp','.h') -or $_.Name -eq 'CMakeLists.txt'
        } | ForEach-Object {
            $tail = $_.FullName.Substring($source.Length).TrimStart('\','/')
            $target = Join-Path $destination $tail
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
            Copy-Item -LiteralPath $_.FullName -Destination $target
        }
    }
    $workspace = "Workspace { members: [`"packages/editor-core`", `"apps/$Backend`"], toolchain: `"0.0.25`" }`n"
    [IO.File]::WriteAllText((Join-Path $stage 'workspace.blood'), $workspace, [Text.UTF8Encoding]::new($false))
    $lock = Join-Path $script:ScabRoot "locks/$Backend.lock"
    if (Test-Path -LiteralPath $lock) { Copy-Item -LiteralPath $lock -Destination (Join-Path $stage 'package.lock') }
    return $stage
}
