using Microsoft.Win32;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace ToolchainSetup;

public sealed class InstallResult
{
    public bool Success { get; init; }
    public string Message { get; init; } = "";
}

public sealed class InstalledTool
{
    public required ToolchainDefinition Definition { get; init; }
    public required string InstallPath { get; init; }
    public required List<string> BinPaths { get; init; }
}

/// <summary>安装/卸载核心：校验 payload、解压或调用官方引导器、写 PATH 与注册表。</summary>
public sealed class InstallEngine
{
    public const string ProductName = "WinToolchain";
    public const string ProductVersion = "1.0.0";
    public const string RegistryRoot = @"Software\WinToolchainSetup";
    public const string UninstallRegistryKey = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\WinToolchainSetup";

    private readonly string _packageRoot;
    private readonly Options _options;
    private readonly ToolchainCatalog _catalog;
    private readonly string _payloadsDir;

    public Action<string>? Log { get; set; }
    public Action<int, int>? Progress { get; set; }

    public InstallEngine(string packageRoot, Options options, ToolchainCatalog catalog)
    {
        _packageRoot = packageRoot;
        _options = options;
        _catalog = catalog;
        _payloadsDir = ManifestLoader.PayloadsDir(packageRoot, options);
    }

    public InstallResult Run()
    {
        try
        {
            return _options.Uninstall ? Uninstall() : Install();
        }
        catch (Exception ex)
        {
            Emit($"[FAIL] {ex.Message}");
            if (Environment.GetEnvironmentVariable("WINTOOLCHAIN_DEBUG") == "1") Emit(ex.ToString());
            return new InstallResult { Success = false, Message = ex.Message };
        }
    }

    private void Emit(string message) => Log?.Invoke(message);

    private static RegistryKey OpenScope(InstallScope scope, bool writable)
        => scope == InstallScope.Machine ? Registry.LocalMachine : Registry.CurrentUser;
    // 说明：上面的 OpenBaseKey 不直接可写；实际读写使用 OpenScopeSubKey。

    private static RegistryKey? OpenScopeSubKey(InstallScope scope, string subKey, bool writable)
    {
        using var baseKey = OpenScope(scope, writable);
        return baseKey.OpenSubKey(subKey, writable);
    }

    private static RegistryKey OpenOrCreateSubKey(RegistryKey parent, string subKey)
        => parent.OpenSubKey(subKey, true) ?? parent.CreateSubKey(subKey, true);

    private string InstallRoot => Path.GetFullPath(_options.InstallDir);

    private List<ToolchainDefinition> SelectedTools()
    {
        var all = _catalog.Tools;
        if (string.IsNullOrWhiteSpace(_options.Versions) || _options.Versions.Trim().Equals("all", StringComparison.OrdinalIgnoreCase))
            return all.ToList();
        var wanted = _options.Versions.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries);
        var result = new List<ToolchainDefinition>();
        foreach (var id in wanted)
        {
            var tool = all.FirstOrDefault(t => t.Id.Equals(id, StringComparison.OrdinalIgnoreCase))
                ?? throw new InvalidOperationException($"清单中不存在版本 id：{id}");
            if (!result.Contains(tool)) result.Add(tool);
        }
        return result;
    }

    private InstallResult Install()
    {
        var selected = SelectedTools();
        if (selected.Count == 0) throw new InvalidOperationException("没有选择任何工具链");

        var root = InstallRoot;
        var driveRoot = Path.GetPathRoot(root);
        if (string.IsNullOrWhiteSpace(root) || string.Equals(root, driveRoot, StringComparison.OrdinalIgnoreCase))
            throw new InvalidOperationException($"安装位置无效：{_options.InstallDir}");
        if (_options.Scope == InstallScope.Machine && !PathEnv.IsAdministrator())
            throw new InvalidOperationException("为所有用户安装需要管理员权限，请右键“以管理员身份运行”");
        if (selected.Any(t => t.Family == "msvc") && !PathEnv.IsAdministrator())
            throw new InvalidOperationException("安装 MSVC Build Tools 需要管理员权限，请右键“以管理员身份运行”，或只选择 MinGW 版本");

        Directory.CreateDirectory(root);
        Emit($"[*] 安装位置：{root}（范围：{(_options.Scope == InstallScope.Machine ? "所有用户" : "当前用户")}）");
        Emit($"[*] 选择 {selected.Count} 个工具：{string.Join(", ", selected.Select(t => t.Id))}");

        var oldBinPaths = ReadRegisteredBinPaths();
        var installed = new List<InstalledTool>();
        for (var i = 0; i < selected.Count; i++)
        {
            var tool = selected[i];
            Emit($"[{i + 1}/{selected.Count}] 安装 {tool.Name}");
            var result = InstallTool(tool, root);
            installed.Add(result);
            Progress?.Invoke(i + 1, selected.Count + 1);
        }

        // 先移除本产品旧记录里的 PATH，再追加本次安装的 bin 目录。
        var oldRemoved = PathEnv.Remove(_options.Scope, oldBinPaths);
        if (oldRemoved > 0) Emit($"[PATH] 移除旧的 {oldRemoved} 个条目");
        var newBins = installed.SelectMany(t => t.BinPaths).Distinct(StringComparer.OrdinalIgnoreCase).ToList();
        if (_options.NoPath)
        {
            Emit("[PATH] 已按 --no-path 跳过写入");
        }
        else
        {
            var added = PathEnv.Add(_options.Scope, newBins);
            Emit($"[PATH] 新增 {added} 个条目（已存在的不重复添加）");
        }

        WriteRegistry(installed, root, newBins);
        Emit("[REG] 已写入安装注册表与卸载项");
        Progress?.Invoke(selected.Count + 1, selected.Count + 1);

        var message = $"已安装 {installed.Count} 个工具链到 {root}";
        Emit("[OK] " + message);
        return new InstallResult { Success = true, Message = message };
    }

    private string EnsurePayload(ToolchainDefinition tool)
    {
        var rel = tool.Payload.Replace('/', Path.DirectorySeparatorChar).Replace('\\', Path.DirectorySeparatorChar);
        var path = Path.GetFullPath(Path.Combine(_payloadsDir, rel));
        var payloadRoot = Path.GetFullPath(_payloadsDir) + Path.DirectorySeparatorChar;
        if (!path.StartsWith(payloadRoot, StringComparison.OrdinalIgnoreCase))
            throw new InvalidOperationException($"payload 路径越界：{tool.Payload}");

        if (!File.Exists(path))
        {
            if (string.IsNullOrWhiteSpace(tool.Url))
                throw new FileNotFoundException($"缺少 payload：{path}，且清单没有下载 URL", path);
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            Emit($"[下载] {tool.Name}");
            Emit($"  {tool.Url}");
            DownloadFile(tool.Url, path + ".part");
            if (File.Exists(path)) File.Delete(path);
            File.Move(path + ".part", path);
        }

        if (!string.IsNullOrWhiteSpace(tool.Sha256))
        {
            var actual = Sha256Hex(path);
            if (!actual.Equals(tool.Sha256, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException($"SHA-256 不匹配：{Path.GetFileName(path)}（期望 {tool.Sha256}，实际 {actual}）");
            Emit("[校验] SHA-256 通过");
        }
        else
        {
            Emit("[校验] 清单未提供 SHA-256，跳过哈希校验（仍由官方 URL 下载）");
        }
        return path;
    }

    private static void DownloadFile(string url, string destination)
    {
        using var handler = new SocketsHttpHandler { AllowAutoRedirect = true, AutomaticDecompression = System.Net.DecompressionMethods.All };
        using var client = new HttpClient(handler) { Timeout = TimeSpan.FromMinutes(60) };
        client.DefaultRequestHeaders.UserAgent.ParseAdd("WinToolchainSetup/1.0");
        using var response = client.GetAsync(url, HttpCompletionOption.ResponseHeadersRead).GetAwaiter().GetResult();
        response.EnsureSuccessStatusCode();
        using var input = response.Content.ReadAsStreamAsync().GetAwaiter().GetResult();
        using var output = File.Create(destination);
        input.CopyTo(output);
    }

    private static string Sha256Hex(string path)
    {
        using var sha = SHA256.Create();
        using var stream = File.OpenRead(path);
        return Convert.ToHexString(sha.ComputeHash(stream)).ToLowerInvariant();
    }

    private InstalledTool InstallTool(ToolchainDefinition tool, string root)
    {
        var payload = EnsurePayload(tool);
        var target = Path.Combine(root, tool.Family, tool.Id);
        var binPaths = new List<string>();

        if (tool.InstallKind == "zip")
        {
            var staging = target + ".staging-" + Guid.NewGuid().ToString("N");
            try
            {
                Directory.CreateDirectory(staging);
                Emit($"[解压] {Path.GetFileName(payload)}");
                ZipFile.ExtractToDirectory(payload, staging, true);

                var compilerNames = tool.Compilers.Count > 0 ? tool.Compilers : new List<string> { "gcc.exe" };
                var compiler = compilerNames.Select(name => FindFile(staging, name)).FirstOrDefault(p => p != null)
                    ?? throw new InvalidDataException($"压缩包内找不到编译器：{string.Join("/", compilerNames)}");
                var binDir = Path.GetDirectoryName(compiler)!;
                if (!Path.GetFileName(binDir).Equals("bin", StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException($"编译器不在 bin 目录下：{compiler}");
                var toolRoot = Path.GetDirectoryName(binDir)!;

                if (Directory.Exists(target))
                {
                    if (!_options.Force)
                        throw new InvalidOperationException($"目标已存在：{target}（使用 --force 覆盖）");
                    Directory.Delete(target, true);
                }
                Directory.CreateDirectory(Path.GetDirectoryName(target)!);
                if (Path.GetFullPath(toolRoot).Equals(Path.GetFullPath(staging), StringComparison.OrdinalIgnoreCase))
                    Directory.Move(staging, target);
                else
                    Directory.Move(toolRoot, target);
                binPaths.Add(Path.Combine(target, "bin"));
            }
            finally
            {
                TryDeleteDirectory(staging);
            }
        }
        else if (tool.InstallKind == "vs-buildtools")
        {
            Directory.CreateDirectory(Path.GetDirectoryName(target)!);
            var args = new StringBuilder();
            args.Append($"--installPath \"{target}\" --quiet --wait --norestart --nocache --includeRecommended");
            foreach (var component in tool.Components)
                args.Append($" --add \"{component}\"");
            var code = RunProcess(payload, args.ToString(), tool.Name);
            if (code != 0 && code != 3010)
                throw new InvalidOperationException($"VS Build Tools 安装器返回 {code}（0=成功，3010=需要重启）");
            if (code == 3010) Emit("[警告] VS Build Tools 报告需要重启系统，安装已完成");
            var cl = FindCompilerUnder(target, "cl.exe");
            if (cl == null) throw new InvalidDataException($"安装完成但未找到 cl.exe（可能组件未安装）：{target}");
            binPaths.Add(Path.GetDirectoryName(cl)!);
        }
        else
        {
            throw new InvalidOperationException($"不支持的安装类型：{tool.InstallKind}");
        }

        // 统一验证目标中需要的编译器文件存在。
        foreach (var name in tool.Compilers)
        {
            if (!File.Exists(Path.Combine(target, "bin", name)) &&
                FindHiddenFile(target, name) == null)
            {
                throw new InvalidDataException($"安装后校验失败：找不到 {name}（{target}）");
            }
        }
        Emit($"[完成] {tool.Id} -> {target}");
        return new InstalledTool { Definition = tool, InstallPath = target, BinPaths = binPaths };
    }

    private static string? FindFile(string root, string fileName)
    {
        foreach (var file in Directory.EnumerateFiles(root, fileName, SearchOption.AllDirectories))
            return file;
        return null;
    }

    private static string? FindHiddenFile(string root, string fileName) => FindFile(root, fileName);

    private static string? FindCompilerUnder(string root, string fileName)
    {
        if (Directory.Exists(Path.Combine(root, "VC", "Tools", "MSVC")))
        {
            var msvcRoot = Path.Combine(root, "VC", "Tools", "MSVC");
            foreach (var versionDir in Directory.EnumerateDirectories(msvcRoot).OrderByDescending(d => d, StringComparer.OrdinalIgnoreCase))
            {
                var candidate = Path.Combine(versionDir, "bin", "Hostx64", "x64", fileName);
                if (File.Exists(candidate)) return candidate;
            }
        }
        return FindFile(root, fileName);
    }

    private int RunProcess(string exe, string arguments, string label)
    {
        Emit($"[执行] {Path.GetFileName(exe)} {arguments}");
        var psi = new ProcessStartInfo(exe, arguments)
        {
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };
        using var process = new Process { StartInfo = psi };
        process.OutputDataReceived += (_, e) => { if (e.Data != null) Emit("  " + e.Data); };
        process.ErrorDataReceived += (_, e) => { if (e.Data != null) Emit("  [stderr] " + e.Data); };
        if (!process.Start()) throw new InvalidOperationException($"无法启动：{exe}");
        process.BeginOutputReadLine();
        process.BeginErrorReadLine();
        process.WaitForExit();
        Emit($"[退出码] {label}: {process.ExitCode}");
        return process.ExitCode;
    }

    private string[] ReadRegisteredBinPaths()
    {
        using var key = OpenScopeSubKey(_options.Scope, RegistryRoot, false);
        return key?.GetValue("BinPaths") as string[] ?? Array.Empty<string>();
    }

    private void WriteRegistry(List<InstalledTool> installed, string root, List<string> binPaths)
    {
        using var baseKey = OpenScope(_options.Scope, true);
        using var key = OpenOrCreateSubKey(baseKey, RegistryRoot);
        key.SetValue("InstallDir", root, RegistryValueKind.String);
        key.SetValue("Scope", _options.Scope == InstallScope.Machine ? "machine" : "user", RegistryValueKind.String);
        key.SetValue("Version", ProductVersion, RegistryValueKind.String);
        key.SetValue("InstalledAtUtc", DateTime.UtcNow.ToString("O"), RegistryValueKind.String);
        key.SetValue("BinPaths", binPaths.ToArray(), RegistryValueKind.MultiString);

        using (var toolsKey = OpenOrCreateSubKey(key, "Toolchains"))
        {
            foreach (var subName in toolsKey.GetSubKeyNames()) toolsKey.DeleteSubKeyTree(subName, false);
            foreach (var item in installed)
            {
                using var tk = toolsKey.CreateSubKey(item.Definition.Id, true);
                tk.SetValue("Name", item.Definition.Name, RegistryValueKind.String);
                tk.SetValue("Family", item.Definition.Family, RegistryValueKind.String);
                tk.SetValue("Version", item.Definition.Version, RegistryValueKind.String);
                tk.SetValue("InstallPath", item.InstallPath, RegistryValueKind.String);
                tk.SetValue("BinPaths", item.BinPaths.ToArray(), RegistryValueKind.MultiString);
            }
        }

        using var uninstall = OpenOrCreateSubKey(baseKey, UninstallRegistryKey);
        var exe = Environment.ProcessPath ?? Path.Combine(_packageRoot, "ToolchainSetup.exe");
        var scopeArg = _options.Scope == InstallScope.Machine ? "machine" : "user";
        uninstall.SetValue("DisplayName", "WinToolchain Setup (MinGW-w64 + MSVC Build Tools)", RegistryValueKind.String);
        uninstall.SetValue("DisplayVersion", ProductVersion, RegistryValueKind.String);
        uninstall.SetValue("Publisher", "WinAPI++ / WinToolchain", RegistryValueKind.String);
        uninstall.SetValue("InstallLocation", root, RegistryValueKind.String);
        uninstall.SetValue("UninstallString", $"\"{exe}\" --uninstall --scope {scopeArg}", RegistryValueKind.String);
        uninstall.SetValue("QuietUninstallString", $"\"{exe}\" --uninstall --scope {scopeArg} --silent", RegistryValueKind.String);
        uninstall.SetValue("NoModify", 1, RegistryValueKind.DWord);
        uninstall.SetValue("NoRepair", 1, RegistryValueKind.DWord);
    }

    private InstallResult Uninstall()
    {
        if (_options.Scope == InstallScope.Machine && !PathEnv.IsAdministrator())
            throw new InvalidOperationException("卸载所有用户的安装需要管理员权限");

        using var baseKey = OpenScope(_options.Scope, true);
        using var key = baseKey.OpenSubKey(RegistryRoot, true);
        if (key == null)
        {
            Emit("[*] 未找到本产品的安装记录");
            return new InstallResult { Success = true, Message = "没有找到安装记录" };
        }

        var binPaths = key.GetValue("BinPaths") as string[] ?? Array.Empty<string>();
        var removed = PathEnv.Remove(_options.Scope, binPaths);
        Emit($"[PATH] 移除 {removed} 个条目");

        var installDir = key.GetValue("InstallDir") as string ?? "";
        using (var toolsKey = key.OpenSubKey("Toolchains", false))
        {
            if (toolsKey != null)
            {
                foreach (var id in toolsKey.GetSubKeyNames())
                {
                    using var tk = toolsKey.OpenSubKey(id, false);
                    if (tk == null) continue;
                    var family = tk.GetValue("Family") as string ?? "";
                    var toolPath = tk.GetValue("InstallPath") as string ?? "";
                    if (family == "msvc" && toolPath.Length > 0)
                        UninstallMsvcTool(id, toolPath);
                    else if (family == "mingw" && toolPath.Length > 0)
                        TryDeleteDirectory(toolPath, log: true);
                }
            }
        }

        key.Dispose();
        baseKey.DeleteSubKeyTree(RegistryRoot, false);
        baseKey.DeleteSubKeyTree(UninstallRegistryKey, false);
        Emit("[REG] 已移除安装注册表与卸载项");

        // 仅删除空目录，避免误删用户自定义安装根目录中的其它文件。
        if (installDir.Length > 0 && Directory.Exists(installDir))
        {
            TryDeleteEmptyDir(Path.Combine(installDir, "mingw"));
            TryDeleteEmptyDir(Path.Combine(installDir, "msvc"));
            TryDeleteEmptyDir(installDir);
        }
        Emit("[OK] 卸载完成");
        return new InstallResult { Success = true, Message = "卸载完成" };
    }

    private void UninstallMsvcTool(string id, string toolPath)
    {
        try
        {
            var tool = _catalog.Tools.FirstOrDefault(t => t.Id.Equals(id, StringComparison.OrdinalIgnoreCase));
            if (tool == null) return;
            var rel = tool.Payload.Replace('/', Path.DirectorySeparatorChar).Replace('\\', Path.DirectorySeparatorChar);
            var payload = Path.Combine(_payloadsDir, rel);
            if (!File.Exists(payload)) return;
            var code = RunProcess(payload, $"--uninstall --installPath \"{toolPath}\" --quiet --wait --norestart", tool.Name + " 卸载");
            if (code != 0 && code != 3010) Emit($"[警告] VS Build Tools 卸载器返回 {code}，请到“安装的应用”手动检查");
            TryDeleteEmptyDir(toolPath);
        }
        catch (Exception ex)
        {
            Emit($"[警告] 无法调用 MSVC 卸载器：{ex.Message}");
        }
    }

    private void TryDeleteDirectory(string path, bool log = false)
    {
        try
        {
            if (Directory.Exists(path))
            {
                Directory.Delete(path, true);
                if (log) Emit($"[删除] {path}");
            }
        }
        catch (Exception ex)
        {
            if (log) Emit($"[警告] 删除失败 {path}：{ex.Message}");
        }
    }

    private void TryDeleteEmptyDir(string path)
    {
        try
        {
            if (Directory.Exists(path) && !Directory.EnumerateFileSystemEntries(path).Any())
                Directory.Delete(path, false);
        }
        catch { /* 目录被占用则保留 */ }
    }
}
