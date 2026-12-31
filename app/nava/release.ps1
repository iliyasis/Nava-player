param([string]$WixDll)
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot\..\.."
& powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\build.ps1"
if ($LASTEXITCODE) { throw 'Release build failed' }
$name = 'Nava-0.1.0-ui-preview-x64'
$dest = "$PWD\out\release"
New-Item -ItemType Directory -Force $dest | Out-Null
$stage = Join-Path $env:TEMP ([guid]::NewGuid().ToString())
New-Item -ItemType Directory $stage | Out-Null
try {
    $argsWix = @('build','app\nava\win\installer.wxs','-arch','x64','-intermediateFolder',"$stage\obj",'-out',"$stage\$name.msi")
    if ($WixDll) { dotnet --roll-forward Major $WixDll @argsWix }
    else { wix @argsWix }
    if ($LASTEXITCODE) { throw 'MSI build failed' }
    Copy-Item out\Nava "$stage\Nava" -Recurse
    New-Item "$stage\Nava\portable.flag" -ItemType File | Out-Null
    Compress-Archive "$stage\Nava" "$stage\$name-portable.zip"
    Expand-Archive "$stage\$name-portable.zip" "$stage\verify"
    $probe = & "$stage\verify\Nava\Nava.exe" --probe | Out-String
    if ($LASTEXITCODE -or !$probe.Replace('/','\').Contains("dir: $stage\verify\Nava\Data")) {
        throw "Portable catalog check failed: $probe"
    }
    $hashes = foreach ($file in @("$name.msi","$name-portable.zip")) {
        Copy-Item "$stage\$file" $dest -Force
        "$((Get-FileHash "$dest\$file").Hash)  $file"
    }
    $hashes | Set-Content "$dest\$name-SHA256.txt" -Encoding ASCII
    $hashes
} finally {
    Remove-Item $stage -Force -Recurse
}
