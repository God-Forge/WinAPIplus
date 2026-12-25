using System;
using System.Collections.Generic;
using System.IO;
using System.Text;

namespace WinAPPSetup;

sealed class IdeInfo
{
    public string Name { get; init; } = "";
    public string Path { get; init; } = "";
    public bool Found => Path.Length > 0;
}

sealed class InstallResult
{
    public bool Success;
    public string Message = "";
    public List<IdeInfo> Ides = new();
}

/// <summary>安装逻辑：复制文件、设置环境变量、检测 IDE、生成示例项目。</summary>
sealed class Installer
{
    private readonly string _packageRoot;
    private readonly Options _options;

    public Action<string>? Log { get; set; }
    public Action<int, int>? Progress { get; set; }

    public Installer(string packageRoot, Options options)
    {
        _packageRoot = packageRoot;
        _options = options;
    }

    public InstallResult Run()
    {
        var result = new InstallResult();
        try
        {
            Log?.Invoke($"[*] 安装目录: {_options.InstallDir}");
            Progress?.Invoke(0, 100);

            PrepareDirectory();
            Progress?.Invoke(10, 100);

            CopyPayload();
            Progress?.Invoke(50, 100);

            if (!_options.NoEnv)
            {
                Environment.SetEnvironmentVariable(
                    "WINPP_HOME", _options.InstallDir, EnvironmentVariableTarget.User);
                Log?.Invoke($"[+] WINPP_HOME = {_options.InstallDir}");
            }
            Progress?.Invoke(60, 100);

            result.Ides = DetectIdes();
            foreach (var ide in result.Ides)
            {
                Log?.Invoke(ide.Found
                    ? $"[+] {ide.Name}: {ide.Path}"
                    : $"[!] {ide.Name}: 未找到");
            }
            Progress?.Invoke(75, 100);

            GenerateProjects(result.Ides);

            if (_options.Inject)
            {
                InjectIntoIdes(result.Ides);
            }
            Progress?.Invoke(100, 100);

            result.Success = true;
            result.Message = "安装完成";
        }
        catch (Exception ex)
        {
            result.Success = false;
            result.Message = ex.Message;
        }
        return result;
    }

    // ---------------------------------------------------------------
    // IDE 注入：复制头文件 + RedPanda autolink.json
    // ---------------------------------------------------------------
    private void InjectIntoIdes(List<IdeInfo> ides)
    {
        var redPanda = ides.Find(i => i.Name == "RedPanda-C++");
        if (redPanda is { Found: true })
        {
            var ok = InjectRedPanda(redPanda.Path, out var message);
            Log?.Invoke((ok ? "[+] " : "[!] ") + message);

            var altOk = UpdateAutolink(out var altMessage);
            Log?.Invoke((altOk ? "[+] " : "[!] ") + altMessage);
        }

        var devCpp = ides.Find(i => i.Name == "Dev-C++");
        if (devCpp is { Found: true })
        {
            var ok = InjectDevCpp(devCpp.Path, out var message);
            Log?.Invoke((ok ? "[+] " : "[!] ") + message);
        }
    }

    private bool InjectRedPanda(string redPandaPath, out string message)
    {
        try
        {
            var mingwInclude = Path.Combine(redPandaPath, "mingw64", "include");
            if (!Directory.Exists(mingwInclude))
            {
                message = $"未找到 {mingwInclude}";
                return false;
            }

            var src = Path.Combine(_options.InstallDir, "include", "winpp");
            var dst = Path.Combine(mingwInclude, "winpp");
            CopyDirectory(src, dst);

            var singleHeader = Path.Combine(_options.InstallDir, "WinAPIplus.h");
            if (File.Exists(singleHeader))
            {
                File.Copy(singleHeader, Path.Combine(mingwInclude, "WinAPIplus.h"), true);
            }

            message = $"头文件已注入：{dst}";
            return true;
        }
        catch (UnauthorizedAccessException)
        {
            message = "权限不足，请以管理员身份运行安装器";
            return false;
        }
        catch (Exception ex)
        {
            message = ex.Message;
            return false;
        }
    }

    private bool InjectDevCpp(string devCppPath, out string message)
    {
        // Dev-C++ 5.x 没有 autolink 机制，只复制头文件到它的 MinGW include
        try
        {
            var mingwInclude = Path.Combine(devCppPath, "MinGW64", "include");
            if (!Directory.Exists(mingwInclude))
                mingwInclude = Path.Combine(devCppPath, "MinGW", "include");
            if (!Directory.Exists(mingwInclude))
            {
                message = "未找到 Dev-C++ 的 MinGW include 目录";
                return false;
            }

            var src = Path.Combine(_options.InstallDir, "include", "winpp");
            var dst = Path.Combine(mingwInclude, "winpp");
            CopyDirectory(src, dst);
            message = $"头文件已注入：{dst}";
            return true;
        }
        catch (UnauthorizedAccessException)
        {
            message = "权限不足，请以管理员身份运行安装器";
            return false;
        }
        catch (Exception ex)
        {
            message = ex.Message;
            return false;
        }
    }

    /// <summary>向 RedPanda 的 autolink.json 追加/更新条目（单文件编译自动链接系统库）。</summary>
    private static bool UpdateAutolink(out string message)
    {
        var appData = Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData);
        var path = Path.Combine(appData, "RedPandaIDE", "autolink.json");
        if (!File.Exists(path))
        {
            message = $"未找到 autolink.json（{path}）";
            return false;
        }

        FileStream fs;
        try
        {
            fs = new FileStream(path, FileMode.Open, FileAccess.ReadWrite, FileShare.ReadWrite);
        }
        catch (IOException)
        {
            message = "autolink.json 被占用（RedPanda-C++ 可能正在运行），请关闭后重试";
            return false;
        }
        catch (UnauthorizedAccessException)
        {
            message = "无法打开 autolink.json（RedPanda-C++ 可能正在运行并独占文件）：请关闭 IDE 后重试，或以管理员身份运行";
            return false;
        }

        try
        {
            string text;
            using (var reader = new StreamReader(fs, Encoding.UTF8, false, 1024, leaveOpen: true))
            {
                text = reader.ReadToEnd();
            }

            if (text.LastIndexOf(']') < 0)
            {
                message = "autolink.json 格式异常";
                return false;
            }

            const string links = "-luser32 -lgdi32 -lshell32 -ladvapi32 -lole32 -loleaut32 -luuid -lws2_32";
            var headers = new[] { "winpp/winpp.hpp", "WinAPIplus.h" };
            var changed = false;

            foreach (var header in headers)
            {
                var headerToken = "\"" + header + "\"";
                var pos = text.IndexOf(headerToken, StringComparison.Ordinal);
                if (pos >= 0)
                {
                    var objEnd = text.IndexOf('}', pos);
                    var linksPos = text.IndexOf("\"links\"", pos, StringComparison.Ordinal);
                    if (linksPos >= 0 && (objEnd < 0 || linksPos < objEnd))
                    {
                        var colon = text.IndexOf(':', linksPos + 7);
                        var quote1 = colon >= 0 ? text.IndexOf('"', colon + 1) : -1;
                        var quote2 = quote1 >= 0 ? text.IndexOf('"', quote1 + 1) : -1;
                        if (quote1 >= 0 && quote2 > quote1)
                        {
                            var current = text.Substring(quote1 + 1, quote2 - quote1 - 1);
                            if (current != links)
                            {
                                text = text.Substring(0, quote1 + 1) + links + text.Substring(quote2);
                                changed = true;
                            }
                        }
                    }
                    continue;
                }

                var idx = text.LastIndexOf(']');
                var before = text.Substring(0, idx).TrimEnd();
                var after = text.Substring(idx);
                var needsComma = before.Length > 0 && before[before.Length - 1] != '[';
                var entry =
                    "\n    {\n        \"header\": \"" + header + "\",\n" +
                    "        \"links\": \"" + links + "\"\n    }";
                text = before + (needsComma ? "," : "") + entry + "\n" + after;
                changed = true;
            }

            if (!changed)
            {
                message = "autolink.json 已包含 winpp 与 WinAPIplus.h 自动链接条目";
                return true;
            }

            var bytes = new UTF8Encoding(false).GetBytes(text);
            fs.SetLength(0);
            fs.Position = 0;
            fs.Write(bytes, 0, bytes.Length);
            fs.Flush();

            message = "已写入 autolink.json（RedPanda 单文件编译将自动链接系统库）";
            return true;
        }
        catch (IOException)
        {
            message = "写入 autolink.json 失败（RedPanda-C++ 可能正在运行），请关闭后重试";
            return false;
        }
        catch (UnauthorizedAccessException)
        {
            message = "无法写入 autolink.json：请关闭 RedPanda-C++ 后重试，或以管理员身份运行";
            return false;
        }
        finally
        {
            fs.Dispose();
        }
    }

    private void PrepareDirectory()
    {
        if (Directory.Exists(_options.InstallDir))
        {
            if (!_options.Force)
            {
                // GUI 模式在点击安装前已确认；命令行模式要求显式 --force
                throw new InvalidOperationException(
                    $"目录已存在：{_options.InstallDir}（使用 --force 覆盖）");
            }
            Directory.Delete(_options.InstallDir, true);
        }
        Directory.CreateDirectory(_options.InstallDir);
    }

    private void CopyPayload()
    {
        foreach (var item in new[] { "include", "lib", "cmake" })
        {
            var src = Path.Combine(_packageRoot, item);
            if (!Directory.Exists(src)) continue;
            var dst = Path.Combine(_options.InstallDir, item);
            CopyDirectory(src, dst);
            Log?.Invoke($"[+] 已复制 {item}");
        }

        var singleHeader = Path.Combine(_packageRoot, "WinAPIplus.h");
        if (File.Exists(singleHeader))
        {
            File.Copy(singleHeader, Path.Combine(_options.InstallDir, "WinAPIplus.h"), true);
            Log?.Invoke("[+] 已复制 WinAPIplus.h");
        }
    }

    private static void CopyDirectory(string src, string dst)
    {
        Directory.CreateDirectory(dst);
        foreach (var file in Directory.GetFiles(src))
        {
            File.Copy(file, Path.Combine(dst, Path.GetFileName(file)), true);
        }
        foreach (var dir in Directory.GetDirectories(src))
        {
            CopyDirectory(dir, Path.Combine(dst, Path.GetFileName(dir)));
        }
    }

    // ---------------------------------------------------------------
    // IDE 检测
    // ---------------------------------------------------------------
    public static List<IdeInfo> DetectIdes()
    {
        return new List<IdeInfo>
        {
            new() { Name = "Visual Studio", Path = FindVisualStudio() ?? "" },
            new() { Name = "Dev-C++", Path = FindDevCpp() ?? "" },
            new() { Name = "RedPanda-C++", Path = FindRedPanda() ?? "" },
        };
    }

    private static string? FindVisualStudio()
    {
        var roots = new List<string>();
        var pf = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles);
        var pf86 = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
        if (pf.Length > 0) roots.Add(Path.Combine(pf, "Microsoft Visual Studio"));
        if (pf86.Length > 0 && pf86 != pf) roots.Add(Path.Combine(pf86, "Microsoft Visual Studio"));

        foreach (var root in roots)
        {
            if (!Directory.Exists(root)) continue;
            foreach (var year in Directory.GetDirectories(root))
            {
                foreach (var edition in Directory.GetDirectories(year))
                {
                    if (Directory.Exists(Path.Combine(edition, "Common7", "IDE")))
                        return edition;
                }
            }
        }
        return null;
    }

    private static string? FindDevCpp()
    {
        var candidates = new[]
        {
            @"C:\Program Files (x86)\Dev-Cpp",
            @"C:\Program Files\Dev-Cpp",
            @"D:\Program Files (x86)\Dev-Cpp",
            @"D:\Program Files\Dev-Cpp",
        };
        foreach (var p in candidates)
        {
            if (File.Exists(Path.Combine(p, "devcpp.exe"))) return p;
        }

        try
        {
            using var uninstall = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(
                @"SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall");
            if (uninstall != null)
            {
                foreach (var sub in uninstall.GetSubKeyNames())
                {
                    using var sk = uninstall.OpenSubKey(sub);
                    if (sk?.GetValue("DisplayName") is not string name) continue;
                    if (!name.Contains("Dev-C++", StringComparison.OrdinalIgnoreCase)) continue;
                    if (sk.GetValue("InstallLocation") is not string loc) continue;
                    if (loc.Length > 0 && File.Exists(Path.Combine(loc, "devcpp.exe"))) return loc;
                }
            }
        }
        catch
        {
            // 注册表不可用则忽略
        }
        return null;
    }

    private static string? FindRedPanda()
    {
        var candidates = new[]
        {
            @"C:\Program Files\RedPanda-Cpp",
            @"D:\Program Files\RedPanda-Cpp",
            @"C:\Program Files (x86)\RedPanda-Cpp",
        };
        foreach (var p in candidates)
        {
            if (File.Exists(Path.Combine(p, "RedPandaIDE.exe"))) return p;
        }
        return null;
    }

    // ---------------------------------------------------------------
    // 生成示例项目
    // ---------------------------------------------------------------
    private void GenerateProjects(List<IdeInfo> ides)
    {
        var exDir = Path.Combine(_options.InstallDir, "examples");
        Directory.CreateDirectory(exDir);

        var includeDir = Path.Combine(_options.InstallDir, "include");

        // 示例源码
        var mainSrc = """
            #include <winpp/winpp.hpp>

            #include <cstdio>

            int main() {
                auto r = winpp::ok(42);
                std::printf("Result: %d\n", r.value());

                winpp::sys::process_options opts;
                opts.command_line = "cmd /c echo hello from WinAPI++";
                opts.capture_stdout = true;
                auto p = winpp::sys::run(opts);
                if (p) std::printf("%s", p.value().out.c_str());

                std::printf("time: %s\n",
                            winpp::sys::format_time(winpp::sys::local_time()).c_str());
                return 0;
            }
            """;
        File.WriteAllText(Path.Combine(exDir, "main.cpp"), mainSrc, new UTF8Encoding(false));

        // Dev-C++ / RedPanda 共用的 .dev
        var devContent =
            "[Project]\n" +
            "FileName=WinAPPDemo.dev\n" +
            "Name=WinAPPDemo\n" +
            "Type=1\n" +
            "Ver=2\n" +
            "ObjFiles=\n" +
            $"Includes={includeDir}\n" +
            $"Libs=-L{Path.Combine(_options.InstallDir, "lib", "mingw-ucrt-x64")} -lwinpp -luser32 -lgdi32 -lshell32 -ladvapi32 -lole32 -lws2_32\n" +
            "PrivateResource=\n" +
            "ResourceIncludes=\n" +
            "MakeIncludes=\n" +
            "Compiler=-DUNICODE -D_UNICODE -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_WIN32_WINNT=0x0A00\n" +
            "CppCompiler=\n" +
            "Linker=\n" +
            "IsCpp=1\n" +
            "Icon=\n" +
            "ExeOutput=\n" +
            "ObjectOutput=\n" +
            "LogOutput=\n" +
            "LogOutputEnabled=0\n" +
            "OverrideOutput=0\n" +
            "OverrideOutputName=\n" +
            "HostApplication=\n" +
            "UseCustomMakefile=0\n" +
            "CustomMakefile=\n" +
            "CommandLine=\n" +
            "Folders=\n" +
            "IncludeVersionInfo=0\n" +
            "SupportXPThemes=0\n" +
            "CompilerSet=0\n" +
            "CompilerSettings=0000000000000000000000\n" +
            "UnitCount=1\n" +
            "\n" +
            "[Unit1]\n" +
            "FileName=main.cpp\n" +
            "CompileCpp=1\n" +
            "Folder=\n" +
            "Compile=1\n" +
            "Link=1\n" +
            "Priority=1000\n" +
            "OverrideBuildCmd=0\n" +
            "BuildCmd=\n";
        File.WriteAllText(Path.Combine(exDir, "WinAPPDemo.dev"), devContent, new UTF8Encoding(false));
        Log?.Invoke($"[+] 已生成 {Path.Combine(exDir, "WinAPPDemo.dev")}");

        // Visual Studio 项目（仅在检测到时）
        var vs = ides.Find(i => i.Name == "Visual Studio");
        if (vs is { Found: true })
        {
            var guid = Guid.NewGuid().ToString().ToUpperInvariant();
            var libDir = Path.Combine(_options.InstallDir, "lib", "msvc-x64");
            var vcx = $"""
                <?xml version="1.0" encoding="utf-8"?>
                <Project DefaultTargets="Build" ToolsVersion="17.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
                  <ItemGroup Label="ProjectConfigurations">
                    <ProjectConfiguration Include="Release|x64">
                      <Configuration>Release</Configuration>
                      <Platform>x64</Platform>
                    </ProjectConfiguration>
                  </ItemGroup>
                  <PropertyGroup Label="Globals">
                    <ProjectGuid>{guid}</ProjectGuid>
                    <RootNamespace>WinAPPDemo</RootNamespace>
                    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>
                  </PropertyGroup>
                  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
                  <PropertyGroup Label="Configuration">
                    <ConfigurationType>Application</ConfigurationType>
                    <PlatformToolset>$(DefaultPlatformToolset)</PlatformToolset>
                  </PropertyGroup>
                  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.props" />
                  <ItemDefinitionGroup>
                    <ClCompile>
                      <AdditionalIncludeDirectories>{includeDir};%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
                      <PreprocessorDefinitions>WIN32_LEAN_AND_MEAN;NOMINMAX;UNICODE;_UNICODE;_WIN32_WINNT=0x0A00;%(PreprocessorDefinitions)</PreprocessorDefinitions>
                      <LanguageStandard>stdcpp17</LanguageStandard>
                      <AdditionalOptions>/utf-8 %(AdditionalOptions)</AdditionalOptions>
                    </ClCompile>
                    <Link>
                      <AdditionalDependencies>winpp.lib;user32.lib;gdi32.lib;shell32.lib;advapi32.lib;ole32.lib;ws2_32.lib;%(AdditionalDependencies)</AdditionalDependencies>
                      <AdditionalLibraryDirectories>{libDir};%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>
                    </Link>
                  </ItemDefinitionGroup>
                  <ItemGroup>
                    <ClCompile Include="main.cpp" />
                  </ItemGroup>
                  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />
                </Project>
                """;
            File.WriteAllText(Path.Combine(exDir, "WinAPPDemo.vcxproj"), vcx, new UTF8Encoding(true));
            Log?.Invoke($"[+] 已生成 {Path.Combine(exDir, "WinAPPDemo.vcxproj")}");
        }
    }
}
