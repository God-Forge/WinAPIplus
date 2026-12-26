# 下载 .NET 8 / .NET 10 Desktop Runtime (x64) 官方安装器到 payloads/redist/
# 用法：pwsh -NoProfile -File toolchain-installer-cs/scripts/fetch-runtimes.ps1
param([string]$Manifest = "")
$ErrorActionPreference = "Stop"
$project = Split-Path -Parent $PSScriptRoot
$redist = Join-Path $project "payloads\redist"
if (-not $Manifest) { $Manifest = Join-Path $redist "runtimes.json" }
if (-not (Test-Path $Manifest)) { throw "找不到运行时清单：$Manifest" }
$base = Split-Path -Parent ([System.IO.Path]::GetFullPath($Manifest))
$json = Get-Content -Raw -Encoding UTF8 $Manifest | ConvertFrom-Json
foreach ($rt in $json.runtimes) {
    $dest = Join-Path $base $rt.file
    $need = $true
    if (Test-Path $dest) {
        $actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $dest).Hash.ToLowerInvariant()
        if ($actual -eq $rt.sha256.ToLowerInvariant()) { $need = $false; Write-Host "[跳过] $($rt.name) SHA-256 已匹配" }
        else { Write-Host "[重下] $($rt.name) 哈希不匹配" }
    }
    if (-not $need) { continue }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dest) | Out-Null
    $tmp = "$dest.part"
    Write-Host "[下载] $($rt.name) <- $($rt.url)"
    Invoke-WebRequest -Uri $rt.url -OutFile $tmp -MaximumRedirection 10
    $actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $tmp).Hash.ToLowerInvariant()
    if ($actual -ne $rt.sha256.ToLowerInvariant()) { Remove-Item -LiteralPath $tmp -Force; throw "SHA-256 不匹配：$($rt.name)" }
    Move-Item -LiteralPath $tmp -Destination $dest -Force
    Write-Host "[完成] $($rt.name)"
}
