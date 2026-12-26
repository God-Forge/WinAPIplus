# 组装可发布目录与 zip（不下载 MinGW 大文件；如需完整离线包先运行 fetch-payloads.ps1）
$ErrorActionPreference = "Stop"
$project = Split-Path -Parent $PSScriptRoot
$root = Split-Path -Parent $project
$publish = Join-Path $project "out\publish-folder"
$name = "ToolchainSetup-1.0.0-win-x64"
$dist = Join-Path $root "dist"
$bundle = Join-Path $dist $name

if (-not (Test-Path (Join-Path $publish "ToolchainSetup.exe"))) {
    throw "未找到 $publish\ToolchainSetup.exe，请先执行 dotnet publish -o out/publish-folder（见 README）"
}
if (Test-Path $bundle) { Remove-Item -Recurse -Force -LiteralPath $bundle }
New-Item -ItemType Directory -Force -Path (Join-Path $bundle "payloads\msvc") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $bundle "scripts") | Out-Null
Copy-Item -Path (Join-Path $publish "*") -Destination $bundle -Recurse -Force
Copy-Item -LiteralPath (Join-Path $project "payloads\manifest.json") -Destination (Join-Path $bundle "payloads\manifest.json") -Force
Copy-Item -LiteralPath (Join-Path $project "payloads\msvc\vs_buildtools_2019.exe") -Destination (Join-Path $bundle "payloads\msvc\vs_buildtools_2019.exe") -Force
Copy-Item -LiteralPath (Join-Path $project "payloads\msvc\vs_buildtools_2022.exe") -Destination (Join-Path $bundle "payloads\msvc\vs_buildtools_2022.exe") -Force
Copy-Item -LiteralPath (Join-Path $project "scripts\fetch-payloads.ps1") -Destination (Join-Path $bundle "scripts\fetch-payloads.ps1") -Force
Copy-Item -LiteralPath (Join-Path $project "scripts\fetch-runtimes.ps1") -Destination (Join-Path $bundle "scripts\fetch-runtimes.ps1") -Force
Copy-Item -LiteralPath (Join-Path $project "README.md") -Destination (Join-Path $bundle "README.md") -Force

# 内置独立的 .NET 8 / .NET 10 Desktop Runtime 安装器（redist/）
$redist = Join-Path $project "payloads\redist"
if (Test-Path $redist) {
    New-Item -ItemType Directory -Force -Path (Join-Path $bundle "redist") | Out-Null
    Copy-Item -Path (Join-Path $redist "*") -Destination (Join-Path $bundle "redist") -Force
}

# 若本地已有 MinGW zip，也一并带上，形成完整离线包（可选）。
$mingwPayloads = Join-Path $project "payloads\mingw"
if (Test-Path $mingwPayloads) {
    New-Item -ItemType Directory -Force -Path (Join-Path $bundle "payloads\mingw") | Out-Null
    Copy-Item -Path (Join-Path $mingwPayloads "*.zip") -Destination (Join-Path $bundle "payloads\mingw") -Force -ErrorAction SilentlyContinue
}

$zip = Join-Path $dist "$name.zip"
if (Test-Path $zip) { Remove-Item -Force -LiteralPath $zip }
Compress-Archive -Path $bundle -DestinationPath $zip -CompressionLevel Optimal
Write-Host "已生成：$bundle"
Write-Host "已生成：$zip"
