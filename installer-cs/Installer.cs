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
            $"Libs=-L{Path.Combine(_options.InstallDir, "lib", "mingw-ucrt-x64")} -lwinpp -luser32 -lgdi32 -lshell32 -ladvapi32 -lole32\n" +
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
                      <AdditionalDependencies>winpp.lib;user32.lib;gdi32.lib;shell32.lib;advapi32.lib;ole32.lib;%(AdditionalDependencies)</AdditionalDependencies>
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
