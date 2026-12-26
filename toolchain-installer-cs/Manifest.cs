using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace ToolchainSetup;

public sealed class ToolchainCatalog
{
    public int Schema { get; set; } = 1;
    public List<ToolchainDefinition> Tools { get; set; } = new();
}

public sealed class ToolchainDefinition
{
    public string Id { get; set; } = "";
    public string Family { get; set; } = "";
    public string Name { get; set; } = "";
    public string Version { get; set; } = "";
    public bool Lts { get; set; } = true;
    public string InstallKind { get; set; } = "";
    public string Payload { get; set; } = "";
    public string Url { get; set; } = "";
    public string Sha256 { get; set; } = "";
    public List<string> Components { get; set; } = new();
    public List<string> Compilers { get; set; } = new();
    public string Description { get; set; } = "";
}

public static class ManifestLoader
{
    public static string PayloadsDir(string packageRoot, Options options)
        => Path.GetFullPath(options.PayloadsDir ?? Path.Combine(packageRoot, "payloads"));

    public static string ManifestPath(string packageRoot, Options options)
    {
        if (!string.IsNullOrWhiteSpace(options.ManifestPath))
            return Path.GetFullPath(options.ManifestPath);
        return Path.Combine(PayloadsDir(packageRoot, options), "manifest.json");
    }

    public static ToolchainCatalog Load(string manifestPath)
    {
        if (!File.Exists(manifestPath))
            throw new FileNotFoundException($"找不到版本清单：{manifestPath}", manifestPath);
        var json = File.ReadAllText(manifestPath);
        var opts = new JsonSerializerOptions { PropertyNameCaseInsensitive = true, ReadCommentHandling = JsonCommentHandling.Skip, AllowTrailingCommas = true };
        var catalog = JsonSerializer.Deserialize<ToolchainCatalog>(json, opts)
            ?? throw new InvalidDataException("manifest.json 内容为空或格式无效");
        Validate(catalog);
        return catalog;
    }

    private static void Validate(ToolchainCatalog catalog)
    {
        if (catalog.Schema != 1) throw new InvalidDataException($"不支持的清单 schema：{catalog.Schema}");
        if (catalog.Tools.Count == 0) throw new InvalidDataException("清单中没有工具");
        var ids = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var idRe = new Regex("^[A-Za-z0-9][A-Za-z0-9._-]*$", RegexOptions.CultureInvariant);
        foreach (var t in catalog.Tools)
        {
            var id = t.Id ?? "";
            if (!idRe.IsMatch(id)) throw new InvalidDataException($"非法工具 id：{t.Id}");
            if (!ids.Add(id)) throw new InvalidDataException($"重复工具 id：{t.Id}");
            if (t.Family != "mingw" && t.Family != "msvc") throw new InvalidDataException($"工具 {t.Id} 的 family 必须是 mingw 或 msvc");
            if (t.InstallKind != "zip" && t.InstallKind != "vs-buildtools") throw new InvalidDataException($"工具 {t.Id} 的 installKind 不支持：{t.InstallKind}");
            if (string.IsNullOrWhiteSpace(t.Payload) || Path.IsPathRooted(t.Payload) || t.Payload.Split('/', '\\').Any(p => p == ".."))
                throw new InvalidDataException($"工具 {t.Id} 的 payload 必须是 payloads 下的相对路径");
            if (!string.IsNullOrWhiteSpace(t.Sha256) && !Regex.IsMatch(t.Sha256, "^[0-9A-Fa-f]{64}$"))
                throw new InvalidDataException($"工具 {t.Id} 的 sha256 不是 64 位十六进制");
        }
    }
}
