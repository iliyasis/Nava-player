# Builds out\Nava: the program and the licences of what is built in. Run it from anywhere:
#   powershell -ExecutionPolicy Bypass -File app\nava\build.ps1
# It needs Blood 0.0.23 and LLVM's clang and lld-link, on the PATH or in %LOCALAPPDATA%\Programs, and the C++ build tools of Visual Studio.
param([switch]$Preview)
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot\..\.."
$llvm = "$env:LOCALAPPDATA\Programs\llvm-19"
if (-not (Test-Path "$llvm\bin\clang.exe")) { $llvm = Split-Path (Split-Path (Get-Command clang.exe).Source) }
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood-0.0.23\bin;$llvm\bin;$env:PATH"
$env:BLOOD_CACHE_DIR = "$env:LOCALAPPDATA\Temp\nava-build-cache"
blood pkg fetch
if ($LASTEXITCODE) { exit 1 }

$app = if ($Preview) { 'out\Nava-Preview' } else { 'out\Nava' }
$new = if ($Preview) { 'out\.Nava-Preview' } else { 'out\.Nava' }
if (Test-Path $new) { Remove-Item -Recurse -Force $new }
New-Item -ItemType Directory -Force $new | Out-Null
blood build --release nava.main -o "$new\Nava.exe"
if ($LASTEXITCODE) { exit 1 }

# A program with a window and no console: that is one number in its head (2 instead of 3).
$exe = (Resolve-Path "$new\Nava.exe").Path
$b = [IO.File]::ReadAllBytes($exe)
$b[[BitConverter]::ToInt32($b, 0x3C) + 0x5C] = 2
[IO.File]::WriteAllBytes($exe, $b)

# Its icon, when the artwork branch has added one.
$icoPath = "app\nava\win\icon.ico"
if (Test-Path $icoPath) {
    Add-Type -Namespace Win -Name Res -MemberDefinition @'
[DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr BeginUpdateResource(string file, bool clear);
[DllImport("kernel32", SetLastError = true)] public static extern bool UpdateResource(IntPtr h, IntPtr type, IntPtr name, ushort lang, byte[] data, int size);
[DllImport("kernel32", SetLastError = true)] public static extern bool EndUpdateResource(IntPtr h, bool discard);
'@
    $ico = [IO.File]::ReadAllBytes((Resolve-Path $icoPath).Path)
    $h = [Win.Res]::BeginUpdateResource($exe, $false)
    [byte[]]$list = $ico[0..5]; $good = $h -ne [IntPtr]::Zero
    for ($i = 1; $i -le [BitConverter]::ToUInt16($ico, 4); $i++) {
        $e = 6 + 16 * ($i - 1); $size = [BitConverter]::ToInt32($ico, $e + 8); $at = [BitConverter]::ToInt32($ico, $e + 12)
        $good = $good -and [Win.Res]::UpdateResource($h, 3, $i, 0, $ico[$at..($at + $size - 1)], $size)
        $list += $ico[$e..($e + 11)] + [BitConverter]::GetBytes([uint16]$i)
    }
    $good = $good -and [Win.Res]::UpdateResource($h, 14, 1, 0, $list, $list.Length)
    if (-not ([Win.Res]::EndUpdateResource($h, -not $good) -and $good)) { throw 'The icon does not get into the program.' }
    Copy-Item $icoPath $new
}

# Vazirmatn travels beside the program so both languages draw with the same bundled face.
$fontDst = "$new\fonts"
New-Item -ItemType Directory -Force $fontDst | Out-Null
Get-ChildItem 'app\nava\fonts' -File | Where-Object { $_.Extension -in '.ttf', '.txt' } | Copy-Item -Destination $fontDst

$utf8 = New-Object Text.UTF8Encoding $false
$all = ''
foreach ($f in @('NOTICE', 'LICENSE', 'licenses\Blood-LICENSE.txt', 'licenses\Blood-THIRD-PARTY-NOTICES.md', 'licenses\Blood-UNICODE-LICENSE.txt', 'app\nava\fonts\Vazirmatn-OFL.txt')) {
    if (Test-Path $f) { $all += "`n`n======== $f ========`n`n" + [IO.File]::ReadAllText((Resolve-Path $f).Path) }
}
[IO.File]::WriteAllText("$PWD\$new\NOTICES.txt", $all.TrimStart(), $utf8)

# Never recursively delete an active build or a user's portable library.
$backup = "$app-old-$([guid]::NewGuid())"
if (Test-Path $app) {
    if ((Test-Path "$app\Data") -or (Test-Path "$app\portable.flag")) { throw "Portable data in $app. Build with -Preview or move the portable folder first." }
    if (Test-Path "$app\Nava.exe") {
        try { [IO.File]::Open((Resolve-Path "$app\Nava.exe").Path,'Open','Read','None').Dispose() }
        catch { throw "Nava is in use. Close it or build with -Preview. Previous files were kept." }
    }
    Move-Item $app $backup
}
try { Move-Item $new $app } catch {
    if (Test-Path $backup) { Move-Item $backup $app }
    throw
}
if (Test-Path $backup) { Remove-Item -Recurse -Force $backup }
"$app  {0:N1} MB" -f ((Get-ChildItem -Recurse $app | Measure-Object Length -Sum).Sum / 1MB)
