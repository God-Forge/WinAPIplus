using System;
using System.IO;

namespace WinAPPSetup;

/// <summary>命令行参数。</summary>
sealed class Options
{
    public string InstallDir { get; set; } = "";
    public bool Silent { get; set; }
    public bool NoEnv { get; set; }
    public bool Force { get; set; }
    public bool ShowHelp { get; set; }
    public bool Gui { get; set; }

    /// <summary>是否注入到 IDE（RedPanda 单文件编译支持），默认开启。</summary>
    public bool Inject { get; set; } = true;

    public static Options Parse(string[] args)
    {
        var o = new Options();
        o.InstallDir = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "WinAPI++");

        for (int i = 0; i < args.Length; i++)
        {
            switch (args[i])
            {
                case "--silent":
                case "-s":
                    o.Silent = true;
                    break;
                case "--no-env":
                    o.NoEnv = true;
                    break;
                case "--inject":
                    o.Inject = true;
                    break;
                case "--no-inject":
                    o.Inject = false;
                    break;
                case "--force":
                case "-f":
                    o.Force = true;
                    break;
                case "--help":
                case "-h":
                case "-?":
                    o.ShowHelp = true;
                    break;
                case "--dir":
                case "-d":
                    if (i + 1 < args.Length) o.InstallDir = args[++i];
                    break;
                default:
                    if (!args[i].StartsWith("-")) o.InstallDir = args[i];
                    break;
            }
        }

        o.Gui = !o.Silent && !o.ShowHelp;
        return o;
    }

    public static string HelpText =>
        """
        WinAPI++ 安装程序

        用法:
          WinAPPSetup.exe                 启动图形界面
          WinAPPSetup.exe --silent        静默安装（使用默认目录）
          WinAPPSetup.exe --dir <路径>    指定安装目录
          WinAPPSetup.exe --no-env        不设置 WINPP_HOME 环境变量
          WinAPPSetup.exe --no-inject     不注入 IDE（默认注入，单文件可编译）
          WinAPPSetup.exe --force         覆盖已存在的目录
          WinAPPSetup.exe --help          显示本帮助

        注入说明:
          注入会把 winpp 头文件与 WinAPIplus.h 复制到 RedPanda-C++ 的
          MinGW include 目录，并写入 RedPanda 的 autolink.json 自动链接
          系统库（user32/gdi32/shell32/advapi32/ole32/oleaut32/uuid/ws2_32）。
          之后在 IDE 里新建单个 .cpp，直接 #include <winpp/winpp.hpp>
          或 #include <WinAPIplus.h> 即可编译，无需建项目。
          注意：写入 Program Files 需要管理员权限。

        退出码:
          0  成功
          1  安装失败
          2  参数错误
        """;
}
