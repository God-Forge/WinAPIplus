# 下载清单中全部工具链 payload 到 payloads/ 目录（用于制作离线完整包）
# 用法：pwsh -NoProfile -File toolchain-installer-cs/scripts/fetch-payloads.ps1
param([string]$Manifest = "")
$ErrorActionPreference = "Stop"
$project = Split-Path -Parent $PSScriptRoot
$payloadRoot = Join-Path $project "payloads"
if (-not $Manifest) { $Manifest = Join-Path $payloadRoot "manifest.json" }
if (-not (Test-Path $Manifest)) { throw "找不到清单：$Manifest" }
$manifestFull = [System.IO.Path]::GetFullPath($Manifest)
$payloadBase = [System.IO.Path]::GetFullPath((Split-Path -Parent $manifestFull))
$json = Get-Content -Raw -Encoding UTF8 $Manifest | ConvertFrom-Json
foreach ($tool in $json.tools) {
    $rel = $tool.payload -replace '/', [System.IO.Path]::DirectorySeparatorChar
    $dest = [System.IO.Path]::GetFullPath((Join-Path $payloadBase $rel))
    if (-not $dest.StartsWith($payloadBase, [System.StringComparison]::OrdinalIgnoreCase)) { throw "非法 payload 路径：$($tool.payload)" }
    $need = $true
    if (Test-Path $dest) {
        if ([string]::IsNullOrWhiteSpace($tool.sha256)) { $need = $false }
        else {
            $actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $dest).Hash.ToLowerInvariant()
            if ($actual -eq $tool.sha256.ToLowerInvariant()) { $need = $false; Write-Host "[跳过] $($tool.id) SHA-256 已匹配" }
            else { Write-Host "[重下] $($tool.id) 现有文件哈希不匹配" }
        }
    }
    if (-not $need) { continue }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dest) | Out-Null
    $tmp = "$dest.part"
    Write-Host "[下载] $($tool.id) <- $($tool.url)"
    Invoke-WebRequest -Uri $tool.url -OutFile $tmp -MaximumRedirection 10
    if (-not [string]::IsNullOrWhiteSpace($tool.sha256)) {
        $actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $tmp).Hash.ToLowerInvariant()
        if ($actual -ne $tool.sha256.ToLowerInvariant()) { Remove-Item -LiteralPath $tmp -Force; throw "SHA-256 不匹配：$($tool.id)" }
    }
    Move-Item -LiteralPath $tmp -Destination $dest -Force
    Write-Host "[完成] $($tool.id)"
}
