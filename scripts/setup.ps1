param([Parameter(Mandatory)][ValidateSet('fltk','blood-ui','all')][string]$Backend)
. "$PSScriptRoot/common.ps1"
$ProgressPreference = 'SilentlyContinue'

function Get-VerifiedArchive {
    param([string]$Url, [string]$Name, [string]$Sha256)
    $cache = Join-Path $script:ScabRoot '.tools/downloads'
    New-Item -ItemType Directory -Force -Path $cache | Out-Null
    $file = Join-Path $cache $Name
    if (!(Test-Path -LiteralPath $file) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $Sha256) {
        Write-Host "Downloading $Name"
        Invoke-WebRequest -Uri $Url -OutFile "$file.part"
        if ((Get-FileHash -LiteralPath "$file.part" -Algorithm SHA256).Hash -ne $Sha256) { throw "Invalid checksum: $Name" }
        Move-Item -LiteralPath "$file.part" -Destination $file -Force
    }
    return $file
}

Use-ScabEnvironment -AllowMissingTools
if (!$script:BloodReady) {
    $archive = Get-VerifiedArchive 'https://github.com/anomalyco/blood/releases/download/v0.0.25/blood-0.0.25-windows-x86_64.zip' `
        'blood-0.0.25-windows-x86_64.zip' '5a1b0c39c73243f5371d05e60f9f9880255f1d8e3b5069a86c4c77f4bf81b914'
    Expand-Archive -LiteralPath $archive -DestinationPath "$script:ScabRoot/.tools/blood" -Force
}
if (!$script:Clang -or !(Get-Command lld-link -ErrorAction SilentlyContinue)) {
    $sevenZip = Get-Command 7z -ErrorAction SilentlyContinue
    $extractor = if ($sevenZip) { $sevenZip.Source } else { "${env:ProgramFiles}\7-Zip\7z.exe" }
    if (!(Test-Path -LiteralPath $extractor)) { throw '7-Zip is required to extract the selected LLVM tools: https://www.7-zip.org/' }
    $archive = Get-VerifiedArchive 'https://github.com/llvm/llvm-project/releases/download/llvmorg-21.1.8/LLVM-21.1.8-win64.exe' `
        'LLVM-21.1.8-win64.exe' '7a5386c26497db1691f320121e5b113364dd0274b98e55f15f4dbc00c0450113'
    Invoke-ScabCommand $extractor @('x',$archive,"-o$script:ScabRoot/.tools/llvm",'bin/clang.exe','bin/clang++.exe',
        'bin/clang-cl.exe','bin/lld-link.exe','bin/llvm-ar.exe','bin/llvm-lib.exe','bin/ld.lld.exe','lib/clang/*','LICENSE*','-y','-bso0','-bsp0')
}
Use-ScabEnvironment
$clangBanner = & $script:Clang --version
if (($clangBanner -join ' ') -notmatch 'clang version (\d+)' -or [int]$Matches[1] -lt 19) { throw 'Clang 19 or newer is required.' }

if (!(Find-ScabUpx)) {
    $archive = Get-VerifiedArchive "https://github.com/upx/upx/releases/download/v$script:ScabUpxVersion/upx-$script:ScabUpxVersion-win64.zip" `
        "upx-$script:ScabUpxVersion-win64.zip" '9ff51d1646153b33e8c595b02a4f042fe76be6e7f0abcb752918373ac1f9af04'
    Expand-Archive -LiteralPath $archive -DestinationPath "$script:ScabRoot/.tools" -Force
    if (!(Find-ScabUpx)) { throw "Could not set up UPX $script:ScabUpxVersion." }
}

$backends = if ($Backend -eq 'all') { @('fltk','blood-ui') } else { @($Backend) }
foreach ($item in $backends) {
    if ($item -eq 'fltk') {
        foreach ($command in @('cmake','ninja')) {
            if (!(Get-Command $command -ErrorAction SilentlyContinue)) { throw "$command is missing; install it and run setup again." }
        }
        if (!(Test-Path -LiteralPath "$script:ScabRoot/.tools/fltk-1.4.5/CMakeLists.txt")) {
            $archive = Get-VerifiedArchive 'https://github.com/fltk/fltk/releases/download/release-1.4.5/fltk-1.4.5-source.tar.gz' `
                'fltk-1.4.5-source.tar.gz' 'eede1fb2b8e9c2e581e77082e15252145855c79aad30070ee3b24aabe2f926f1'
            Invoke-ScabCommand tar @('-xzf',$archive,'-C',"$script:ScabRoot/.tools")
        }
    }
    $stage = Prepare-ScabWorkspace $item
    Push-Location $stage
    # Fetch the committed lock into a fresh cache; --frozen would forbid this.
    try { Invoke-ScabCommand $script:Blood @('pkg','fetch') } finally { Pop-Location }
    Write-Host "Ready: $item"
}
