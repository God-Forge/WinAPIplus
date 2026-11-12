using System;
using System.IO;

namespace WinAPPSetup;

static class Program
{
    [STAThread]
    static int Main(string[] args)
    {
        var options = Options.Parse(args);

        if (options.ShowHelp)
        {
            AttachToParentConsole();
            Console.WriteLine(Options.HelpText);
            return 0;
        }

        var packageRoot = AppContext.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar);

        if (options.Silent)
        {
            AttachToParentConsole();
            var installer = new Installer(packageRoot, options)
            {
                Log = msg => Console.WriteLine(msg),
            };
            var result = installer.Run();
            Console.WriteLine(result.Success ? "[OK] " + result.Message : "[FAIL] " + result.Message);
            return result.Success ? 0 : 1;
        }

        return Gui.Run(packageRoot, options);
    }

    /// <summary>命令行模式下附加到父控制台，否则 Console 输出无处可去。</summary>
    private static void AttachToParentConsole()
    {
        if (!Native.AttachConsole(Native.ATTACH_PARENT_PROCESS)) return;

        try
        {
            var stdout = Console.OpenStandardOutput();
            var writer = new StreamWriter(stdout) { AutoFlush = true };
            Console.SetOut(writer);
        }
        catch
        {
            // 附加失败就放弃输出
        }
    }
}
