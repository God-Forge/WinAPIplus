using Microsoft.Win32;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Principal;

namespace ToolchainSetup;

/// <summary>Windows 用户/系统 PATH 的安全读写（保留原 REG_EXPAND_SZ 并广播环境变更）。</summary>
public static class PathEnv
{
    private const string UserEnvSubKey = "Environment";
    private const string MachineEnvSubKey = @"SYSTEM\CurrentControlSet\Control\Session Manager\Environment";

    [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr SendMessageTimeoutW(
        IntPtr hWnd, uint msg, IntPtr wParam, string lParam,
        uint flags, uint timeout, out IntPtr result);

    private const uint WmSettingChange = 0x001A;
    private static readonly IntPtr HwndBroadcast = new(0xFFFF);
    private const uint SmtoAbortIfHung = 0x0002;

    public static bool IsAdministrator()
    {
        try
        {
            using var identity = WindowsIdentity.GetCurrent();
            return new WindowsPrincipal(identity).IsInRole(WindowsBuiltInRole.Administrator);
        }
        catch { return false; }
    }

    private static RegistryKey OpenBase(InstallScope scope)
        => scope == InstallScope.Machine ? Registry.LocalMachine : Registry.CurrentUser;

    private static string SubKey(InstallScope scope)
        => scope == InstallScope.Machine ? MachineEnvSubKey : UserEnvSubKey;

    public static string ReadRaw(InstallScope scope)
    {
        using var baseKey = OpenBase(scope);
        using var key = baseKey.OpenSubKey(SubKey(scope), false);
        if (key == null) return "";
        return key.GetValue("Path", "", RegistryValueOptions.DoNotExpandEnvironmentNames) as string ?? "";
    }

    private static RegistryValueKind ReadKind(InstallScope scope)
    {
        using var baseKey = OpenBase(scope);
        using var key = baseKey.OpenSubKey(SubKey(scope), false);
        if (key == null) return RegistryValueKind.ExpandString;
        try { return key.GetValueKind("Path"); }
        catch { return RegistryValueKind.ExpandString; }
    }

    private static void WriteRaw(InstallScope scope, string value, RegistryValueKind kind)
    {
        using var baseKey = OpenBase(scope);
        using var key = baseKey.OpenSubKey(SubKey(scope), true) ?? baseKey.CreateSubKey(SubKey(scope), true);
        var writeKind = kind == RegistryValueKind.String ? RegistryValueKind.String : RegistryValueKind.ExpandString;
        key.SetValue("Path", value, writeKind);
        // 广播 WM_SETTINGCHANGE，让 Explorer / 新终端读取新 PATH。
        SendMessageTimeoutW(HwndBroadcast, WmSettingChange, IntPtr.Zero, "Environment", SmtoAbortIfHung, 5000, out _);
    }

    private static string Norm(string entry) => entry.Trim().Trim('"').TrimEnd('\\', '/').ToUpperInvariant();

    private static List<string> Split(string raw)
        => raw.Split(';', StringSplitOptions.RemoveEmptyEntries)
              .Select(s => s.Trim()).Where(s => s.Length > 0).ToList();

    public static int Add(InstallScope scope, IEnumerable<string> entries)
    {
        var current = Split(ReadRaw(scope));
        var seen = new HashSet<string>(current.Select(Norm));
        var added = 0;
        foreach (var rawEntry in entries)
        {
            var entry = rawEntry.Trim().Trim('"').TrimEnd('\\', '/');
            if (entry.Length == 0) continue;
            if (!seen.Add(Norm(entry))) continue;
            current.Add(entry);
            added++;
        }
        if (added > 0) WriteRaw(scope, string.Join(";", current), ReadKind(scope));
        return added;
    }

    public static int Remove(InstallScope scope, IEnumerable<string> entries)
    {
        var removeSet = new HashSet<string>(entries.Select(Norm));
        if (removeSet.Count == 0) return 0;
        var current = Split(ReadRaw(scope));
        var kept = current.Where(e => !removeSet.Contains(Norm(e))).ToList();
        var removed = current.Count - kept.Count;
        if (removed > 0) WriteRaw(scope, string.Join(";", kept), ReadKind(scope));
        return removed;
    }

    public static string[] Entries(InstallScope scope) => Split(ReadRaw(scope)).ToArray();
}
