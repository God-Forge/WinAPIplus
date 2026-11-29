using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;

namespace WinAPPSetup;

/// <summary>Win32 原生控件界面的安装向导。</summary>
sealed class Gui
{
    private const string ClassName = "WinAPPSetupClass";
    private static readonly Native.WndProcDelegate WndProcDelegate = WndProc;

    private static IntPtr _hwndMain;
    private static IntPtr _editPath;
    private static IntPtr _btnInstall;
    private static IntPtr _btnBrowse;
    private static IntPtr _progress;
    private static IntPtr _logBox;
    private static IntPtr _ideText;
    private static IntPtr _chkInject;

    private static Installer? _installer;
    private static Options? _options;
    private static readonly StringBuilder LogBuffer = new();

    private const int IdEditPath = 1001;
    private const int IdBrowse = 1002;
    private const int IdInstall = 1003;
    private const int IdProgress = 1004;
    private const int IdLog = 1005;
    private const int IdIde = 1006;
    private const int IdLabel = 1007;
    private const int IdInject = 1008;

    public static int Run(string packageRoot, Options options)
    {
        _options = options;
        _installer = new Installer(packageRoot, options)
        {
            Log = AppendLog,
            Progress = SetProgress,
        };

        Native.InitCommonControls();

        var hInstance = Native.GetModuleHandleW(null);
        var wc = new Native.WNDCLASSEXW
        {
            cbSize = (uint)Marshal.SizeOf<Native.WNDCLASSEXW>(),
            lpfnWndProc = Marshal.GetFunctionPointerForDelegate(WndProcDelegate),
            hInstance = hInstance,
            hCursor = Native.LoadCursorW(IntPtr.Zero, (IntPtr)32512), // IDC_ARROW
            hbrBackground = Native.GetSysColorBrush(15),              // COLOR_BTNFACE
            lpszClassName = ClassName,
        };

        if (Native.RegisterClassExW(ref wc) == 0)
        {
            Native.MessageBoxW(IntPtr.Zero, "注册窗口类失败", "错误",
                Native.MB_OK | Native.MB_ICONERROR);
            return 1;
        }

        _hwndMain = Native.CreateWindowExW(0, ClassName, "WinAPI++ 安装程序",
            Native.WS_OVERLAPPEDWINDOW, 100, 100, 680, 580,
            IntPtr.Zero, IntPtr.Zero, hInstance, IntPtr.Zero);

        if (_hwndMain == IntPtr.Zero)
        {
            Native.MessageBoxW(IntPtr.Zero, "创建窗口失败", "错误",
                Native.MB_OK | Native.MB_ICONERROR);
            return 1;
        }

        Native.ShowWindow(_hwndMain, Native.SW_SHOW);

        Native.MSG msg;
        while (Native.GetMessageW(out msg, IntPtr.Zero, 0, 0) > 0)
        {
            Native.TranslateMessage(ref msg);
            Native.DispatchMessageW(ref msg);
        }
        return (int)msg.wParam;
    }

    private static IntPtr WndProc(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam)
    {
        switch (msg)
        {
            case Native.WM_CREATE:
                CreateControls(hWnd);
                return IntPtr.Zero;

            case Native.WM_COMMAND:
            {
                var id = (int)(wParam.ToInt64() & 0xFFFF);
                if (id == IdBrowse) BrowseFolder();
                else if (id == IdInstall) DoInstall();
                return IntPtr.Zero;
            }

            case Native.WM_CLOSE:
                Native.PostQuitMessage(0);
                return IntPtr.Zero;
        }
        return Native.DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    private static void CreateControls(IntPtr hwnd)
    {
        var hInst = Native.GetModuleHandleW(null);
        var font = Native.GetStockObject(17); // DEFAULT_GUI_FONT

        Create(hwnd, hInst, "STATIC", "安装路径：", Native.SS_LEFT, 16, 16, 200, 20, IdLabel);

        _editPath = Create(hwnd, hInst, "EDIT", _options!.InstallDir,
            Native.WS_BORDER | 0x0004 /* ES_AUTOHSCROLL */,
            16, 40, 520, 26, IdEditPath);

        _btnBrowse = Create(hwnd, hInst, "BUTTON", "浏览...", Native.BS_PUSHBUTTON,
            546, 40, 100, 26, IdBrowse);

        _ideText = Create(hwnd, hInst, "STATIC", "", Native.SS_LEFT,
            16, 78, 640, 96, IdIde);

        _chkInject = Create(hwnd, hInst, "BUTTON",
            "注入到 IDE：复制头文件并写 autolink.json，单文件可直接编译（需管理员权限）",
            Native.BS_AUTOCHECKBOX, 16, 180, 640, 22, IdInject);
        Native.SendMessageW(_chkInject, Native.BM_SETCHECK, (IntPtr)1, IntPtr.Zero);

        _btnInstall = Create(hwnd, hInst, "BUTTON", "开始安装", Native.BS_PUSHBUTTON,
            16, 210, 130, 34, IdInstall);

        _progress = Create(hwnd, hInst, "msctls_progress32", "", 0,
            16, 252, 640, 18, IdProgress);

        _logBox = Create(hwnd, hInst, "EDIT", "",
            Native.WS_BORDER | Native.WS_VSCROLL | Native.ES_MULTILINE
            | Native.ES_READONLY | Native.ES_AUTOVSCROLL,
            16, 282, 640, 244, IdLog);

        foreach (var h in new[] { _editPath, _btnBrowse, _ideText, _chkInject, _btnInstall, _progress, _logBox })
        {
            Native.SendMessageW(h, Native.WM_SETFONT, font, (IntPtr)1);
        }

        var sb = new StringBuilder();
        foreach (var ide in Installer.DetectIdes())
        {
            sb.Append(ide.Found ? "[已找到] " : "[未找到] ");
            sb.Append(ide.Name);
            if (ide.Found) sb.Append(": ").Append(ide.Path);
            sb.Append("\r\n");
        }
        Native.SetWindowTextW(_ideText, sb.ToString());
    }

    private static IntPtr Create(IntPtr parent, IntPtr hInst, string cls, string text,
        int style, int x, int y, int w, int h, int id)
    {
        return Native.CreateWindowExW(0, cls, text,
            Native.WS_CHILD | Native.WS_VISIBLE | style,
            x, y, w, h, parent, (IntPtr)id, hInst, IntPtr.Zero);
    }

    private static void BrowseFolder()
    {
        var bi = new Native.BROWSEINFOW
        {
            hwndOwner = _hwndMain,
            pszDisplayName = new string(' ', 260),
            lpszTitle = "选择安装目录",
            ulFlags = Native.BIF_RETURNONLYFSDIRS | Native.BIF_NEWDIALOGSTYLE,
        };

        var pidl = Native.SHBrowseForFolderW(ref bi);
        if (pidl == IntPtr.Zero) return;

        var path = new StringBuilder(260);
        if (Native.SHGetPathFromIDListW(pidl, path))
        {
            Native.SetWindowTextW(_editPath, path.ToString());
        }
        Marshal.FreeCoTaskMem(pidl);
    }

    private static void DoInstall()
    {
        var sb = new StringBuilder(1024);
        Native.GetWindowTextW(_editPath, sb, 1024);
        _options!.InstallDir = sb.ToString().Trim();

        if (_options.InstallDir.Length == 0)
        {
            Native.MessageBoxW(_hwndMain, "请填写安装路径", "提示",
                Native.MB_OK | Native.MB_ICONWARNING);
            return;
        }

        if (Directory.Exists(_options.InstallDir) && !_options.Force)
        {
            var answer = Native.MessageBoxW(_hwndMain,
                $"目录已存在，是否覆盖？\n{_options.InstallDir}",
                "确认", 0x00000001 /* MB_OKCANCEL */ | Native.MB_ICONWARNING);
            if (answer != 1 /* IDOK */) return;
            _options.Force = true;
        }

        Native.EnableWindow(_btnInstall, false);
        Native.EnableWindow(_btnBrowse, false);

        var injectCheck = Native.SendMessageW(_chkInject, Native.BM_GETCHECK, IntPtr.Zero, IntPtr.Zero);
        _options.Inject = injectCheck != IntPtr.Zero;

        LogBuffer.Clear();
        Native.SetWindowTextW(_logBox, "");

        var result = _installer!.Run();

        if (result.Success)
        {
            Native.SetWindowTextW(_btnInstall, "安装完成");
            Native.MessageBoxW(_hwndMain,
                $"安装完成。\n\n示例项目：{Path.Combine(_options.InstallDir, "examples")}",
                "完成", Native.MB_OK | Native.MB_ICONINFORMATION);
        }
        else
        {
            Native.SetWindowTextW(_btnInstall, "安装失败");
            Native.MessageBoxW(_hwndMain, $"安装失败：\n{result.Message}", "错误",
                Native.MB_OK | Native.MB_ICONERROR);
        }

        Native.EnableWindow(_btnBrowse, true);
    }

    private static void AppendLog(string message)
    {
        LogBuffer.Append(message).Append("\r\n");
        Native.SetWindowTextW(_logBox, LogBuffer.ToString());
    }

    private static void SetProgress(int value, int max)
    {
        Native.SendMessageW(_progress, Native.PBM_SETRANGE32, IntPtr.Zero, (IntPtr)max);
        Native.SendMessageW(_progress, Native.PBM_SETPOS, (IntPtr)value, IntPtr.Zero);
    }
}
