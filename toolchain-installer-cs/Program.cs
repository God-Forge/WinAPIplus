using System;
using System.IO;
using System.Runtime.InteropServices;

namespace ToolchainSetup;

internal static class Program
{
    [DllImport("kernel32.dll")]
    private static extern bool AttachConsole(int processId);
    private const int AttachParentProcess = -1;

    [STAThread]
    private static int Main(string[] args)
    {
        try { Console.OutputEncoding = new System.Text.UTF8Encoding(false); } catch { }
        var options = Options.Parse(args);
        if (!string.IsNullOrEmpty(options.Error))
        {
            AttachConsole(AttachParentProcess);
            Console.Error.WriteLine(options.Error);
            return 2;
        }
        var root = AppContext.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar);

        if (options.ShowHelp)
        {
            AttachConsole(AttachParentProcess);
            Console.WriteLine(Options.HelpText);
            return 0;
        }

        if (options.List || options.Silent || options.Uninstall)
        {
            AttachConsole(AttachParentProcess);
            try
            {
                var manifestPath = ManifestLoader.ManifestPath(root, options);
                if (options.List)
                {
                    var catalog = ManifestLoader.Load(manifestPath);
                    foreach (var t in catalog.Tools)
                        Console.WriteLine($"{t.Id}\t{t.Family}\t{t.Version}\t{(t.Lts ? "LTS" : "standard")}\t{t.Name}");
                    return 0;
                }
                ToolchainCatalog loaded;
                try
                {
                    loaded = ManifestLoader.Load(manifestPath);
                }
                catch
                {
                    if (!options.Uninstall) throw;
                    loaded = new ToolchainCatalog();
                }
                var engine = new InstallEngine(root, options, loaded)
                {
                    Log = m => Console.WriteLine(m),
                    Progress = (done, total) => Console.WriteLine($"[progress] {done}/{total}")
                };
                var result = engine.Run();
                Console.WriteLine(result.Success ? "[OK] " + result.Message : "[FAIL] " + result.Message);
                return result.Success ? 0 : 1;
            }
            catch (Exception ex)
            {
                Console.Error.WriteLine("[FAIL] " + ex.Message);
                return 1;
            }
        }

        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.SetHighDpiMode(HighDpiMode.PerMonitorV2);
        Application.Run(new MainForm(root, options));
        return 0;
    }
}
