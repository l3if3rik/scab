param(
    [Parameter(Mandatory)][ValidateSet('fltk','blood-ui','all')][string]$Backend,
    [switch]$Verify,
    [switch]$NoUpx
)
. "$PSScriptRoot/common.ps1"
Use-ScabEnvironment
$upx = $null
if (!$NoUpx) {
    $upx = Find-ScabUpx
    if (!$upx) { throw "UPX $script:ScabUpxVersion is missing. Run scripts/setup.ps1 -Backend $Backend first, or build with -NoUpx." }
}
$backends = if ($Backend -eq 'all') { @('fltk','blood-ui') } else { @($Backend) }
foreach ($item in $backends) {
    if (!(Test-Path -LiteralPath "$script:ScabRoot/locks/$item.lock")) { throw "The lockfile for $item is missing; run setup.ps1 -Backend $item first." }
    $stage = Prepare-ScabWorkspace $item
    $out = Join-Path $script:ScabRoot "dist/$script:ScabPlatform/$item"
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    if ($item -eq 'fltk') {
        $nativeBuild = Join-Path $script:ScabRoot "build/$script:ScabPlatform/fltk/native"
        $source = Join-Path $script:ScabRoot '.tools/fltk-1.4.5'
        $nativeTests = if ($Verify) { 'ON' } else { 'OFF' }
        Invoke-ScabCommand cmake @('-S', "$stage/apps/fltk/native", '-B', $nativeBuild, '-G', 'Ninja',
            '-DCMAKE_BUILD_TYPE=Release', "-DSCAB_FLTK_SOURCE=$source", "-DCMAKE_C_COMPILER=$script:Clang",
            "-DCMAKE_CXX_COMPILER=$(Join-Path (Split-Path $script:Clang) 'clang++.exe')", "-DSCAB_BUILD_TESTS=$nativeTests")
        Invoke-ScabCommand cmake @('--build', $nativeBuild, '--target', 'scab_fltk', '--parallel')
        if ($Verify) {
            Invoke-ScabCommand cmake @('--build', $nativeBuild, '--target', 'scab_fltk_tests', '--parallel')
            Invoke-ScabCommand ctest @('--test-dir', $nativeBuild, '--output-on-failure')
        }
    }
    Push-Location $stage
    try {
        if ($Verify) {
            Invoke-ScabCommand $script:Blood @('--frozen','test','packages/editor-core')
            Invoke-ScabCommand $script:Blood @('--frozen','test',"apps/$item")
            Invoke-ScabCommand $script:Blood @('--frozen','check')
            Invoke-ScabCommand $script:Blood @('--frozen','lint')
        }
        $entry = if ($item -eq 'fltk') { 'scab.fltk.main' } else { 'scab.blood_ui.main' }
        Invoke-ScabCommand $script:Blood @('--frozen','build',$entry,'-o',"$out/scab-$item.exe")
    } finally { Pop-Location }
    Assert-ScabGuiExecutable "$out/scab-$item.exe"
    if (!$NoUpx) {
        Compress-ScabExecutable -Path "$out/scab-$item.exe" -Upx $upx `
            -BuildDirectory (Join-Path $script:ScabRoot "build/$script:ScabPlatform/$item")
    }
    Copy-ScabNotices $out
    Write-Host "Done: $out/scab-$item.exe"
}
