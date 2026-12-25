# WinAPI++ 构建矩阵验证（pwsh 版）
# 用于 bash 不可用（如本机 bash 指向 WSL）时替代 build_matrix.sh
$ErrorActionPreference = "Continue"

$g = "C:\Program Files\RedPanda-Cpp\mingw64\bin\g++.exe"
$ar = "C:\Program Files\RedPanda-Cpp\mingw64\bin\ar.exe"
$root = Split-Path -Parent $PSScriptRoot
$defs = @("-DWIN32_LEAN_AND_MEAN", "-DNOMINMAX", "-DUNICODE", "-D_UNICODE", "-D_WIN32_WINNT=0x0A00")
$libs = @("-luser32", "-lgdi32", "-lshell32", "-ladvapi32", "-lole32", "-lws2_32")
$tests = Get-ChildItem "$root\tests\*.cpp" | ForEach-Object { $_.FullName }
$outDir = "$root\build\ps_matrix"
New-Item -ItemType Directory -Force $outDir | Out-Null

$pass = 0
$fail = 0
$failed = @()

foreach ($std in @("c++11", "c++17", "c++23")) {
    $opt = "-std=$std"

    # ---------- header-only ----------
    & $g $opt -I "$root\include" -I "$root\third_party" @defs "-DWINPP_HEADER_ONLY" $tests `
        -o "$outDir\h_$std.exe" @libs 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) {
        & "$outDir\h_$std.exe" 2>&1 | Out-Null
        if ($LASTEXITCODE -eq 0) { $pass++; "PASS header-only $std" }
        else { $fail++; $failed += "header-only $std (run)"; "FAIL header-only $std (run)" }
    } else { $fail++; $failed += "header-only $std"; "FAIL header-only $std" }

    # ---------- static（库与用户同一标准）----------
    $objDir = "$outDir\obj_$std"
    New-Item -ItemType Directory -Force $objDir | Out-Null
    $objs = @()
    $ok = $true
    foreach ($f in Get-ChildItem "$root\src\*.cpp") {
        $o = "$objDir\$($f.BaseName).o"
        & $g $opt -DWINPP_STATIC -I "$root\include" @defs -c $f.FullName -o $o 2>&1 | Out-Null
        if ($LASTEXITCODE -ne 0) { $ok = $false; break }
        $objs += $o
    }
    if ($ok) {
        & $ar rcs "$outDir\lib_$std.a" $objs
        & $g $opt -DWINPP_STATIC -I "$root\include" -I "$root\third_party" @defs $tests `
            "$outDir\lib_$std.a" -o "$outDir\s_$std.exe" @libs 2>&1 | Out-Null
        if ($LASTEXITCODE -eq 0) {
            & "$outDir\s_$std.exe" 2>&1 | Out-Null
            if ($LASTEXITCODE -eq 0) { $pass++; "PASS static $std" }
            else { $fail++; $failed += "static $std (run)"; "FAIL static $std (run)" }
        } else { $fail++; $failed += "static $std (link)"; "FAIL static $std (link)" }
    } else { $fail++; $failed += "static $std (compile)"; "FAIL static $std (compile)" }
}

""
"通过 $pass 组，失败 $fail 组"
if ($fail -ne 0) { "失败项："; $failed | ForEach-Object { "  - $_" } }
