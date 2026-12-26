using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace ToolchainSetup;

public sealed class MainForm : Form
{
    private readonly string _packageRoot;
    private readonly Options _baseOptions;
    private ToolchainCatalog? _catalog;

    private readonly TextBox _dirBox = new() { Location = new Point(20, 40), Size = new Size(650, 26), Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right };
    private readonly Button _browseBtn = new() { Text = "浏览...", Location = new Point(680, 38), Size = new Size(110, 30), Anchor = AnchorStyles.Top | AnchorStyles.Right };
    private readonly RadioButton _userRadio = new() { Text = "仅当前用户（无需管理员）", Location = new Point(16, 24), AutoSize = true };
    private readonly RadioButton _machineRadio = new() { Text = "所有用户（HKLM / 系统 PATH，需要管理员）", Location = new Point(260, 24), AutoSize = true };
    private readonly CheckedListBox _toolList = new() { Location = new Point(20, 174), Size = new Size(780, 158), CheckOnClick = true, HorizontalScrollbar = true, IntegralHeight = false, Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right };
    private readonly CheckBox _pathCheck = new() { Text = "写入 PATH（需要时可将工具链 bin 加入环境变量）", Location = new Point(20, 342), AutoSize = true };
    private readonly CheckBox _forceCheck = new() { Text = "覆盖已存在的 MinGW 目录", Location = new Point(430, 342), AutoSize = true };
    private readonly Button _installBtn = new() { Text = "开始安装", Location = new Point(670, 336), Size = new Size(130, 34), Anchor = AnchorStyles.Top | AnchorStyles.Right };
    private readonly ProgressBar _progress = new() { Location = new Point(20, 380), Size = new Size(780, 20), Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right, Minimum = 0, Maximum = 100 };
    private readonly Label _status = new() { Location = new Point(20, 404), Size = new Size(780, 20), AutoSize = false, Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right };
    private readonly TextBox _log = new() { Location = new Point(20, 430), Size = new Size(780, 170), Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, BackColor = Color.White, Font = new Font("Consolas", 9F), Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right };
    private string _lastDefaultDir;
    private bool _installing;

    public MainForm(string packageRoot, Options options)
    {
        _packageRoot = packageRoot;
        _baseOptions = options;
        _lastDefaultDir = Options.DefaultInstallDir(options.Scope);

        Text = "WinToolchain 安装器 — MinGW-w64 + MSVC Build Tools";
        Font = new Font("Microsoft YaHei UI", 9F);
        ClientSize = new Size(820, 620);
        StartPosition = FormStartPosition.CenterScreen;
        MinimumSize = new Size(760, 560);
        MaximizeBox = false;

        var pathLabel = new Label { Text = "安装位置：", Location = new Point(20, 16), AutoSize = true };
        var scopeGroup = new GroupBox { Text = "安装范围（写入注册表与 PATH）", Location = new Point(20, 72), Size = new Size(780, 56), Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right };
        scopeGroup.Controls.Add(_userRadio);
        scopeGroup.Controls.Add(_machineRadio);
        var toolLabel = new Label { Text = "选择要安装的版本（清单含多个长期维护分支）：", Location = new Point(20, 146), AutoSize = true };

        _userRadio.Checked = options.Scope == InstallScope.User;
        _machineRadio.Checked = options.Scope == InstallScope.Machine;
        _dirBox.Text = options.InstallDir.Length > 0 ? options.InstallDir : Options.DefaultInstallDir(options.Scope);
        _pathCheck.Checked = !options.NoPath;
        _forceCheck.Checked = options.Force;

        Controls.AddRange(new Control[] { pathLabel, _dirBox, _browseBtn, scopeGroup, toolLabel, _toolList, _pathCheck, _forceCheck, _installBtn, _progress, _status, _log });
        AcceptButton = _installBtn;

        _browseBtn.Click += OnBrowse;
        _userRadio.CheckedChanged += OnScopeChanged;
        _machineRadio.CheckedChanged += OnScopeChanged;
        _installBtn.Click += OnInstallClick;
        FormClosing += (_, e) => { if (_installing) { e.Cancel = true; MessageBox.Show(this, "正在安装，请等待完成。", "提示", MessageBoxButtons.OK, MessageBoxIcon.Information); } };
        Load += (_, _) => LoadCatalog();
    }

    private void LoadCatalog()
    {
        try
        {
            var manifestPath = ManifestLoader.ManifestPath(_packageRoot, _baseOptions);
            _catalog = ManifestLoader.Load(manifestPath);
            var selected = new HashSet<string>(
                string.IsNullOrWhiteSpace(_baseOptions.Versions) || _baseOptions.Versions.Equals("all", StringComparison.OrdinalIgnoreCase)
                    ? _catalog.Tools.Select(t => t.Id)
                    : _baseOptions.Versions.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries),
                StringComparer.OrdinalIgnoreCase);

            _toolList.Items.Clear();
            foreach (var tool in _catalog.Tools)
            {
                var item = new ToolItem(tool);
                var idx = _toolList.Items.Add(item);
                _toolList.SetItemChecked(idx, selected.Contains(tool.Id));
            }
            _status.Text = PathEnv.IsAdministrator()
                ? "已以管理员身份运行：可安装 MSVC 与所有用户范围。"
                : "当前未以管理员身份运行：只能安装当前用户范围的 MinGW；MSVC 与系统级安装请右键“以管理员身份运行”。";
        }
        catch (Exception ex)
        {
            _installBtn.Enabled = false;
            _status.Text = "清单加载失败：" + ex.Message;
            _log.Text = ex.ToString();
            MessageBox.Show(this, "清单加载失败：\n" + ex.Message, "WinToolchain", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private sealed class ToolItem
    {
        public ToolchainDefinition Tool { get; }
        public ToolItem(ToolchainDefinition tool) => Tool = tool;
        public override string ToString()
            => $"[{(Tool.Lts ? "LTS" : "标准")}] {Tool.Name}  ({Tool.Family} · {Tool.Version} · {Tool.Id})";
    }

    private void OnScopeChanged(object? sender, EventArgs e)
    {
        var scope = _machineRadio.Checked ? InstallScope.Machine : InstallScope.User;
        var newDefault = Options.DefaultInstallDir(scope);
        if (string.Equals(_dirBox.Text.Trim(), _lastDefaultDir, StringComparison.OrdinalIgnoreCase))
            _dirBox.Text = newDefault;
        _lastDefaultDir = newDefault;
    }

    private void OnBrowse(object? sender, EventArgs e)
    {
        using var dlg = new FolderBrowserDialog
        {
            Description = "选择 WinToolchain 安装位置",
            UseDescriptionForTitle = true,
            SelectedPath = Directory.Exists(_dirBox.Text) ? _dirBox.Text : ""
        };
        if (dlg.ShowDialog(this) == DialogResult.OK) _dirBox.Text = dlg.SelectedPath;
    }

    private async void OnInstallClick(object? sender, EventArgs e)
    {
        if (_catalog == null) return;
        var selected = _toolList.CheckedItems.Cast<ToolItem>().Select(x => x.Tool.Id).ToList();
        if (selected.Count == 0)
        {
            MessageBox.Show(this, "请至少选择一个工具链版本。", "WinToolchain", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }
        if (selected.Any(id => _catalog.Tools.First(t => t.Id == id).Family == "msvc"))
        {
            if (!PathEnv.IsAdministrator())
            {
                MessageBox.Show(this, "选择的版本包含 MSVC，需要管理员权限。\n请关闭并以“以管理员身份运行”重新启动本安装器，或取消勾选 MSVC 仅安装 MinGW。", "需要管理员权限", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            if (MessageBox.Show(this, "MSVC Build Tools 由微软官方引导器安装，会下载数 GB 内容并需要较长时间。\n是否继续？", "确认安装 MSVC", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                return;
        }

        var opts = new Options
        {
            InstallDir = _dirBox.Text.Trim(),
            Scope = _machineRadio.Checked ? InstallScope.Machine : InstallScope.User,
            NoPath = !_pathCheck.Checked,
            Force = _forceCheck.Checked,
            ManifestPath = _baseOptions.ManifestPath,
            PayloadsDir = _baseOptions.PayloadsDir,
            Versions = string.Join(",", selected)
        };
        if (string.IsNullOrWhiteSpace(opts.InstallDir))
        {
            MessageBox.Show(this, "安装位置不能为空。", "WinToolchain", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }

        _installing = true;
        SetBusy(true);
        _log.Clear();
        _progress.Value = 0;
        _status.Text = "正在安装，请稍候...";
        try
        {
            var engine = new InstallEngine(_packageRoot, opts, _catalog);
            engine.Log = AppendLogThreadSafe;
            engine.Progress = (done, total) => BeginInvoke(new Action(() =>
            {
                _progress.Value = total > 0 ? Math.Clamp(done * 100 / total, 0, 100) : 0;
                _status.Text = $"进度：{done}/{total}";
            }));
            var result = await Task.Run(() => engine.Run());
            _status.Text = result.Success ? "安装完成" : "安装失败";
            MessageBox.Show(this, result.Message, result.Success ? "安装完成" : "安装失败",
                            MessageBoxButtons.OK, result.Success ? MessageBoxIcon.Information : MessageBoxIcon.Error);
        }
        catch (Exception ex)
        {
            _status.Text = "安装失败";
            AppendLogThreadSafe("[FAIL] " + ex.Message);
            MessageBox.Show(this, ex.Message, "安装失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
        finally
        {
            _installing = false;
            SetBusy(false);
        }
    }

    private void SetBusy(bool busy)
    {
        _installBtn.Enabled = !busy && _catalog != null;
        _browseBtn.Enabled = !busy;
        _dirBox.Enabled = !busy;
        _userRadio.Enabled = !busy;
        _machineRadio.Enabled = !busy;
        _toolList.Enabled = !busy;
        _pathCheck.Enabled = !busy;
        _forceCheck.Enabled = !busy;
    }

    private void AppendLogThreadSafe(string line)
    {
        if (IsDisposed) return;
        if (InvokeRequired) BeginInvoke(new Action<string>(AppendLogThreadSafe), line);
        else _log.AppendText(line + Environment.NewLine);
    }
}
