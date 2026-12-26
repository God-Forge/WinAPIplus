# WinToolchain 安装器（C# / .NET 8 WinForms）

一个可自定义安装位置的 Windows 工具链安装器，内置 **5 个 MinGW-w64 GCC 版本（含最新 GCC 16.2.0）+ 2 个 MSVC Build Tools 长期服务通道**：

| 版本 id | 类型 | 版本 | 说明 |
| --- | --- | --- | --- |
| `mingw-gcc-11.5.0` | MinGW-w64 | GCC 11.5.0 | UCRT / POSIX / SEH，GCC 11 分支末版 |
| `mingw-gcc-12.4.0` | MinGW-w64 | GCC 12.4.0 | UCRT / POSIX / SEH，GCC 12 分支末版 |
| `mingw-gcc-13.3.0` | MinGW-w64 | GCC 13.3.0 | UCRT / POSIX / SEH，GCC 13 分支末版 |
| `mingw-gcc-14.2.0` | MinGW-w64 | GCC 14.2.0 | UCRT / POSIX / SEH，GCC 14 分支末版 |
| `mingw-gcc-16.2.0` | MinGW-w64 | GCC 16.2.0 | UCRT / POSIX / SEH，当前最新稳定版（WinLibs 官方构建） |
| `msvc-2019` | MSVC | v142 / 16.11 LTS 通道 | Visual Studio 2019 Build Tools（v142 C++ 工具） |
| `msvc-2022` | MSVC | v143 / 17.x LTS 通道 | Visual Studio 2022 Build Tools（v143 C++ 工具） |

> GCC 没有官方 “LTS” 命名，清单中 11.5/12.4/13.3/14.2 选取各主要分支末版作为长期维护分支，另加最新稳定版 **GCC 16.2.0**（`lts: false`）；MSVC 使用 VS 2019（16.11 长期服务分支）与 VS 2022（17.x 长期服务通道）官方 Build Tools 引导器。

## 功能

- **图形界面 + 命令行**：无参数启动 WinForms 界面；`--silent` 静默安装；`--list` 列出工具；`--help` 帮助。
- **自定义安装位置**：`--dir <路径>` 或界面“浏览”；默认用户级 `%LOCALAPPDATA%\WinToolchains`，系统级 `%ProgramFiles%\WinToolchains`。
- **注册表**：写入 `HKCU\Software\WinToolchainSetup` 或 `HKLM\Software\WinToolchainSetup`（`InstallDir`、`Version`、`InstalledAtUtc`、`BinPaths`、`Toolchains\<id>` 子键），并写入 `Software\Microsoft\Windows\CurrentVersion\Uninstall\WinToolchainSetup` 卸载项。
- **PATH**：把所选 MinGW 的 `bin`、MSVC 的 `VC\Tools\MSVC\<ver>\bin\Hostx64\x64` 追加到用户/系统 PATH；自动去重、保留其它条目，广播 `WM_SETTINGCHANGE`；卸载时移除已记录条目。
- **卸载**：`--uninstall` 清理注册表、PATH、MinGW 目录，并调用引导器卸载 MSVC。
- **多版本**：默认全部安装；界面可勾选版本；`--versions id1,id2` 直装指定版本。
- **payload 校验**：清单中含官方 URL 与 SHA-256；本地存在 `payloads/` 文件时优先离线使用，否则下载到 `payloads/` 后校验。MSVC 两个官方引导器已随发行包内置；MinGW 压缩包因体积较大默认按清单下载（也可用 `scripts/fetch-payloads.ps1` 提前下载制作完整离线包）。

## 安装器技术栈选择：.NET 8

安装器（`ToolchainSetup.exe`）**选择 .NET 8（LTS）**：

- .NET 8 是长期支持版本，覆盖面比 .NET 10 更广，WinForms 功能完全满足本安装器；
- 当前成品为 **自包含文件夹版**，目标机器不需要预装 .NET 运行时，也不依赖运行时临时解压；
- 便携包另外内置两个**独立的官方 .NET 运行时安装器**（`redist/`，供其它工具或需要 .NET Desktop Runtime 的机器使用）：
  - `.NET Desktop Runtime 8.0.34 (x64)` — `redist/windowsdesktop-runtime-8.0.34-win-x64.exe`
  - `.NET Desktop Runtime 10.0.16 (x64)` — `redist/windowsdesktop-runtime-10.0.16-win-x64.exe`
- 由于安装器自身是自包含的，这两个运行时安装器**不是启动安装器的前置条件**；可双击单独安装，也可在需要 .NET 8/.NET 10 桌面应用时使用。`redist/runtimes.json` 记录版本、官方 URL 与 SHA-256，`scripts/fetch-runtimes.ps1` 可重新下载校验。

## 用法

```powershell
# 图形界面
ToolchainSetup.exe

# 安装当前用户（默认路径，不弹界面）
ToolchainSetup.exe --silent

# 自定义安装位置，仅当前用户的 MinGW 11.5 + 14.2
ToolchainSetup.exe --silent --scope user --dir "D:\Toolchains" --versions mingw-gcc-11.5.0,mingw-gcc-14.2.0

# 为所有用户安装（管理员 PowerShell）
ToolchainSetup.exe --silent --scope machine --dir "D:\Program Files\WinToolchains"

# 卸载当前用户安装
ToolchainSetup.exe --uninstall --silent --scope user

# 查看版本列表
ToolchainSetup.exe --list
```

- 管理员权限：`--scope machine` 与 MSVC Build Tools 需要管理员权限（右键“以管理员身份运行”）。默认用户级 MinGW 安装不需要管理员。
- MSVC 安装由微软官方 `vs_buildtools.exe` 完成，实际下载/安装大小数 GB且需要联网；`--installPath` 指向 `<安装目录>\msvc\<id>`。
- MinGW 安装为 ZIP 解压到 `<安装目录>\mingw\<id>`；`--force` 可覆盖已存在目录。

## 发行包内容

`dist/ToolchainSetup-1.0.0-win-x64/`（或同名 zip）：

```
ToolchainSetup.exe                 # 入口程序（win-x64，.NET 8 自包含）
*.dll / *.json / ...              # 自包含 .NET 8 + WinForms 运行时（目录共约 155MB，无需安装 .NET，运行时不需临时解压）
payloads/manifest.json             # 版本清单（7 个）
payloads/msvc/vs_buildtools_2019.exe
payloads/msvc/vs_buildtools_2022.exe
redist/windowsdesktop-runtime-8.0.34-win-x64.exe   # 独立 .NET 8 Desktop Runtime 安装器
redist/windowsdesktop-runtime-10.0.16-win-x64.exe  # 独立 .NET 10 Desktop Runtime 安装器
redist/runtimes.json               # 运行时清单（版本 / URL / SHA-256）
scripts/fetch-payloads.ps1         # 可选：下载 MinGW zip 以制作完整离线包
scripts/fetch-runtimes.ps1         # 可选：重新下载/校验 .NET 运行时安装器
README.md
```

> 默认发行包含 MSVC 引导器与 .NET 8/.NET 10 运行时安装器；MinGW ZIP 约 200MB/个，默认首次安装时按清单 URL 下载并校验 SHA-256（含最新 GCC 16.2.0）。如需完全离线，运行 `pwsh -NoProfile -File scripts/fetch-payloads.ps1` 后重新打包。

## 构建

```powershell
cd toolchain-installer-cs
dotnet build ToolchainSetup.csproj -c Release
dotnet publish ToolchainSetup.csproj -c Release -r win-x64 --self-contained true `
  -p:PublishSingleFile=false -p:DebugType=None -p:DebugSymbols=false -o out/publish-folder
pwsh -NoProfile -File scripts/build-bundle.ps1
```

## 已验证 / 环境限制

- `dotnet build`：0 警告、0 错误；`dotnet publish` 自包含目录版成功；成品目录 `ToolchainSetup.exe --list` 实测返回 0。
- 曾尝试 `PublishSingleFile + IncludeNativeLibrariesForSelfExtract`，在 DSH 受限 Temp 环境下自解压到 `%TEMP%\.net` 被拒（错误码 5），因此成品默认采用自包含文件夹版，避免运行时临时解压依赖。
- 合成载荷测试：两个假 MinGW ZIP 从 `payloads/` 读取、SHA-256 校验、解压到自定义目录、编译器文件校验均通过。
- 已构建并核对 7 个版本（含 GCC 16.2.0）与 .NET 8/10 运行时安装器清单；成品 `--list` 返回 7 行。
- 当前 DSH 沙箱对工作区内新编译 EXE 的 HKCU 写入返回 `Requested registry access is not allowed`（同一会话中 `reg.exe` 与 PowerShell 写 `HKCU\Environment` 正常），因此本环境未能完成注册表/PATH 写入与卸载的端到端实机验证；代码使用标准 `Microsoft.Win32.Registry` 与 PATH 保留逻辑，在普通用户/管理员会话中应可正常使用（需在真实桌面环境复测）。
- 本机测试会话不是管理员，因此 `--scope machine` 与真实 MSVC 安装未执行；只验证了被明确拒绝并返回错误。
