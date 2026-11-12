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
          WinAPPSetup.exe --force         覆盖已存在的目录
          WinAPPSetup.exe --help          显示本帮助

        退出码:
          0  成功
          1  安装失败
          2  参数错误
        """;
}
