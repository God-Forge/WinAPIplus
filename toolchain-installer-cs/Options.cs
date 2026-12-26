using System;
using System.IO;

namespace ToolchainSetup;

public enum InstallScope { User, Machine }

/// <summary>命令行选项；GUI 也复用同一份选项对象。</summary>
public sealed class Options
{
    public string InstallDir { get; set; } = "";
    public InstallScope Scope { get; set; } = InstallScope.User;
    public bool Silent { get; set; }
    public bool NoPath { get; set; }
    public bool Force { get; set; }
    public bool Uninstall { get; set; }
    public bool List { get; set; }
    public bool ShowHelp { get; set; }
    public string? ManifestPath { get; set; }
    public string? PayloadsDir { get; set; }
    /// <summary>逗号分隔的工具 id；null / all 表示全部。</summary>
    public string? Versions { get; set; }
    public string? Error { get; private set; }

    public static string DefaultInstallDir(InstallScope scope)
    {
        var baseDir = scope == InstallScope.Machine
            ? Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles)
            : Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrEmpty(baseDir)) baseDir = AppContext.BaseDirectory;
        return Path.Combine(baseDir, "WinToolchains");
    }

    public static Options Parse(string[] args)
    {
        var o = new Options();
        for (var i = 0; i < args.Length; i++)
        {
            switch (args[i])
            {
                case "--silent":
                case "-s":
                    o.Silent = true;
                    break;
                case "--no-path":
                    o.NoPath = true;
                    break;
                case "--force":
                case "-f":
                    o.Force = true;
                    break;
                case "--uninstall":
                    o.Uninstall = true;
                    break;
                case "--list":
                    o.List = true;
                    break;
                case "--help":
                case "-h":
                case "-?":
                    o.ShowHelp = true;
                    break;
                case "--all-users":
                    o.Scope = InstallScope.Machine;
                    break;
                case "--scope":
                    if (i + 1 >= args.Length) { o.Error = "--scope 需要一个值（user 或 machine）"; break; }
                    var scope = args[++i].ToLowerInvariant();
                    if (scope == "user") o.Scope = InstallScope.User;
                    else if (scope == "machine") o.Scope = InstallScope.Machine;
                    else o.Error = "--scope 只能是 user 或 machine";
                    break;
                case "--dir":
                case "-d":
                    if (i + 1 >= args.Length) { o.Error = "--dir 需要一个路径"; break; }
                    o.InstallDir = args[++i];
                    break;
                case "--manifest":
                    if (i + 1 >= args.Length) { o.Error = "--manifest 需要一个路径"; break; }
                    o.ManifestPath = args[++i];
                    break;
                case "--payloads":
                    if (i + 1 >= args.Length) { o.Error = "--payloads 需要一个路径"; break; }
                    o.PayloadsDir = args[++i];
                    break;
                case "--versions":
                    if (i + 1 >= args.Length) { o.Error = "--versions 需要一个逗号分隔列表"; break; }
                    o.Versions = args[++i];
                    break;
                default:
                    if (args[i].StartsWith("-"))
                        o.Error = $"未知参数：{args[i]}";
                    else
                        o.InstallDir = args[i];
                    break;
            }
        }
        if (string.IsNullOrWhiteSpace(o.InstallDir))
            o.InstallDir = DefaultInstallDir(o.Scope);
        return o;
    }

    public static string HelpText =>
        """
        WinToolchain 安装器（MinGW-w64 多版本 + MSVC Build Tools）

        用法：
          ToolchainSetup.exe                         启动图形界面
          ToolchainSetup.exe --silent                静默安装全部版本（默认当前用户）
          ToolchainSetup.exe --silent --scope machine 为所有用户安装（需要管理员权限）
          ToolchainSetup.exe --dir <路径>            指定安装位置
          ToolchainSetup.exe --versions <id,...>     只装指定工具（--list 查看 id；all 表示全部）
          ToolchainSetup.exe --no-path               不写入 PATH
          ToolchainSetup.exe --force                 覆盖已存在的 MinGW 目标目录
          ToolchainSetup.exe --uninstall             卸载（移除 Path / 注册表 / 目录）
          ToolchainSetup.exe --payloads <目录>       指定 payloads 目录（manifest.json 所在）
          ToolchainSetup.exe --manifest <文件>       指定清单文件
          ToolchainSetup.exe --list                  列出清单中的工具
          ToolchainSetup.exe --help                  显示本帮助

        说明：
          - 清单内置 4 个 MinGW-w64 GCC 分支末版与 2 个 MSVC 长期服务通道（VS 2019 / VS 2022）。
          - 工具包放在 <payloads>/mingw/*.zip 与 <payloads>/msvc/*.exe；缺失时安装器按清单 URL
            下载到 payloads 目录并校验 SHA-256（清单未给哈希时只校验文件可读）。
          - 安装到 <dir>\mingw\<id> 与 <dir>\msvc\<id>，写入注册表 Software\WinToolchainSetup
            与卸载项，并把 MinGW 的 bin / MSVC 的 Hostx64 bin 追加到用户或系统 PATH。
          - 需要管理员权限的范围：--scope machine / 安装 MSVC Build Tools。
          - 退出码：0 成功；1 失败；2 参数错误。
        """;
}
