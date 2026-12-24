# WinAPI++ API 示例索引（`docs/examples/`）

> 配套逐函数参考：[API.md](API.md) · 示例源码目录：`docs/examples/` · 最后更新：2026-12-24
>
> 示例统一使用**统一 Handle API**：工厂返回 `result<handle>`，具体操作通过各命名空间自由函数完成；命名规范为单单词小写、多词大驼峰。

---

## 1. 编译与运行

所有示例都是**独立单文件**、带 `main()` 的控制台程序，不需要 CMake。未显式定义分发宏时，`include/winpp/compat/export.hpp` 会自动判定为 **header-only**，因此不需要链接 WinAPI++ 库，只需要系统库和包含目录。

MinGW（在仓库根目录执行；先确保 `build/` 存在）：

```bash
mkdir -p build
g++ -std=c++17 -I include docs/examples/01_core_error_result.cpp -o build/01_core_error_result.exe
./build/01_core_error_result.exe
```

- 编译器要求：MinGW-w64 GCC ≥ 11（C++11 / C++17 / C++23），或 MSVC（C++17）。
- 系统库**写在源文件之后**，各示例需要：
  - 01 / 02 / 03 / 05 / 07：不需要额外系统库（kernel32 由 MinGW 默认链接）
  - 04：`-lshell32`
  - 06：`-ladvapi32`
  - 08 / 10 / 12：`-luser32 -lgdi32`
  - 09：`-luser32 -lshell32 -lgdi32`
  - 11：`-lole32 -loleaut32 -luuid`
- RedPanda-C++ 中已配置 autolink 自动链接时，编译可省略 `-l...` 系统库参数。
- **每个 `.cpp` 文件头注释里都写了完整可复制的编译命令**，下面总览表也有库列表。
- IDE 用户（VS / RedPanda-C++ / Dev-C++）：新建 Windows 控制台项目，加入示例源码，包含目录指向 `include/`，源文件保存为 UTF-8 即可。
- 运行环境：Windows。部分示例会显示窗口、写注册表或触碰剪贴板，详见各示例说明。

---

## 2. 示例总览

| # | 示例文件 | 模块（API.md 章节） | 覆盖的主要函数 / 类型 | 运行说明 |
| --- | --- | --- | --- | --- |
| 01 | [01_core_error_result.cpp](examples/01_core_error_result.cpp) | core：错误与结果（§2.1–2.6） | `error`、`result<T>`、`result<void>`、`Ok`、`fail`、`WINPP_TRY`、`WINPP_TRY_VOID` | 控制台，自动退出 |
| 02 | [02_core_handle_string.cpp](examples/02_core_handle_string.cpp) | core：句柄 / traits / 字符串（§2.7–2.9） | `BasicHandle`、`EventHandle`、`MutexHandle`、`FileTraits`、`EventTraits`、`ToUtf8`、`ToWide`、`WideString` | 控制台，自动退出 |
| 03 | [03_compat_shims.cpp](examples/03_compat_shims.cpp) | compat：垫片与宏（§1） | `StringView`、`WStringView`、`span`、`WINPP_CXX_STD`、`WINPP_HAS_STRING_VIEW`、`WINPP_HAS_SPAN` | 控制台；C++11/17/23 均可编译 |
| 04 | [04_fs_file_path.cpp](examples/04_fs_file_path.cpp) | fs：文件与路径（§3） | `fs::open`、`file`、`join`、`GetFullPath`、`exists`、`remove`、`GetKnownFolder` | 在当前目录创建 `WinAPI++DocsExample.txt`，结束时删除 |
| 05 | [05_sys_process.cpp](examples/05_sys_process.cpp) | sys：进程（§4） | `sys::run`、`process::spawn` / `wait` / `kill`、`ProcessOptions`、`ProcessResult` | 启动 `cmd`、`ping` 子进程；`ping` 会被 `kill` 终止 |
| 06 | [06_sys_registry.cpp](examples/06_sys_registry.cpp) | sys：注册表（§5.1） | `sys::key::create` / `open`、`GetString` / `SetString`、`GetDword` / `SetDword`、`RemoveValue` / `RemoveSubkey` / `RemoveTree` | **写 HKCU**：`HKCU\Software\WinAPI++DocsExample`，结束时删除；受限环境会被拒绝 |
| 07 | [07_sys_env_time.cpp](examples/07_sys_env_time.cpp) | sys：环境变量与时间（§5.2–5.3） | `GetEnv` / `SetEnv` / `UnsetEnv` / `ExpandEnv`、`NowLocal` / `NowUtc` / `NowUnixMillis` / `FormatTime`、`SystemTime` | 控制台；只改当前进程环境变量 |
| 08 | [08_ui_window_controls.cpp](examples/08_ui_window_controls.cpp) | ui：窗口 / 控件 / 消息框（§6.1–6.5） | `window`、`WindowOptions`、`button`、`edit`、`ListBox`、`control`、`ShowMessageBox` | 窗口显示约 2 秒后自动关闭；`--messagebox` 额外弹模态框 |
| 09 | [09_ui_dpi_tray_clipboard.cpp](examples/09_ui_dpi_tray_clipboard.cpp) | ui：DPI / 托盘 / 剪贴板（§6.6–6.8） | `EnableDpiAwareness`、`GetWindowDpi`、`TrayIcon`、`GetClipboardText`、`SetClipboardText` | 托盘添加后立刻移除；默认只读剪贴板，`--set-clipboard` 临时写入并恢复 |
| 10 | [10_gdi_draw.cpp](examples/10_gdi_draw.cpp) | gdi：绘制（§7） | `DeviceContext`、`BackBuffer`、`MakePen` / `MakeSolidBrush` / `MakeFont`、`ObjectSelector` | 显示双缓冲绘制窗口约 1.5 秒后自动关闭 |
| 11 | [11_com_comptr.cpp](examples/11_com_comptr.cpp) | com：COM（§8） | `com::initialize` / `uninitialize` / `create`、`ComPtr<T>` | 创建 ShellLink COM 对象，不弹 UI；需在 `uninitialize()` 前析构全部 `ComPtr` |
| 12 | [12_ui_message_loop.cpp](examples/12_ui_message_loop.cpp) | ui：全局消息循环（§6.3） | `MessageLoop` | 窗口显示约 1.5 秒后自动关闭，`MessageLoop()` 返回 0 |

---

## 3. 逐示例说明

### 01 · `01_core_error_result.cpp` — error / result / 错误传播宏

- **位置**：[docs/examples/01_core_error_result.cpp](examples/01_core_error_result.cpp)
- **演示**：
  - `error` 的 `code` / `context` 字段与 `message()` 延迟格式化；
  - `result<T>`：`HasValue()`、`value()`、`error()`、`ValueOr()`、`map()`、`AndThen()`、`operator bool`；
  - `result<void>` 与 `fail()`；
  - `Ok()`、`WINPP_TRY`、`WINPP_TRY_VOID` 的失败短路；
  - `FormatWin32Message()`、`CaptureLastError()`、`IsNotFound()` / `IsAccessDenied()` / `IsAlreadyExists()`。
- **看点**：`WINPP_TRY(v, parsePositive(n))` 在失败时直接把 `error` 返回给调用者；`WINPP_TRY_VOID` 只传错误不绑定值。
- **预期输出**（节选）：

```text
ok: HasValue=1 value=21
map + AndThen: 84
ValueOr on failure: -1
WINPP_TRY ok=10, failure code=87
```

### 02 · `02_core_handle_string.cpp` — BasicHandle / traits / String 与转换

- **位置**：[docs/examples/02_core_handle_string.cpp](examples/02_core_handle_string.cpp)
- **演示**：
  - `ToUtf8()` 返回 `winpp::String`、`ToWide()` 返回 `std::wstring` 的双向转换；`WideString` 的 `str()` / `c_str()` 与隐式转 `const wchar_t*`；
  - `EventHandle`：`IsValid()`、`get()`、`release()`、`reset()`、移动语义、`operator bool` 的替代判断；
  - `traits`：`FileTraits::invalid()`（`INVALID_HANDLE_VALUE`）、`EventTraits::invalid()`（`nullptr`），以及其他别名（`MutexHandle`、`FileHandle` 等）。
- **看点**：`release()` 后需要自己 `CloseHandle`；`reset()` 无参时释放并置空。

### 03 · `03_compat_shims.cpp` — StringView / span / 配置宏

- **位置**：[docs/examples/03_compat_shims.cpp](examples/03_compat_shims.cpp)
- **演示**：
  - `WINPP_CXX_STD`、`WINPP_HAS_STRING_VIEW`、`WINPP_HAS_SPAN` 在不同标准下的取值；
  - `StringView`（C++17+ 是 `std::string_view`，C++11 是 `BasicStringView`）：`size()`、`substr()`、`find()`、`compare()`、`data()`；
  - `WStringView`、`span`：数组构造、指针+长度构造、`size()`、`empty()`、下标访问、迭代。
- **看点**：同一份源码在 C++11/17/23 下输出不同（见下表）：

| 标准 | `WINPP_HAS_STRING_VIEW` | `WINPP_HAS_SPAN` |
| --- | --- | --- |
| C++11 | 0（自研 `BasicStringView`） | 0（自研 `span`） |
| C++17 | 1（`std::string_view`） | 0（自研 `span`） |
| C++23 | 1（`std::string_view`） | 1（`std::span`） |

### 04 · `04_fs_file_path.cpp` — 文件与路径

- **位置**：[docs/examples/04_fs_file_path.cpp](examples/04_fs_file_path.cpp)
- **演示**：
  - `fs::open` 的三种模式：`access::write`（创建/截断）、`access::read`（只读）、`access::read_write`（创建/保留）；
  - 文件句柄（`HandleKind::file`）自由函数：`fs::write`、`fs::GetSize`、`fs::ReadText`、`fs::ReadAll`、`fs::GetNative`，以及 `winpp::close` / `winpp::IsValid`；
  - 路径工具：`fs::join`、`fs::GetFullPath`、`fs::exists`、`fs::remove`、`fs::GetKnownFolder`。
- **看点**：`fs::ReadText` 会把文件指针推到末尾；随后的 `fs::ReadAll` 前用 `fs::GetNative` 拿到的 HANDLE 调用 `SetFilePointer` 回到开头。
- **副作用**：在当前工作目录写 `WinAPI++DocsExample.txt`，结束前 `remove()` 删除。

### 05 · `05_sys_process.cpp` — 进程

- **位置**：[docs/examples/05_sys_process.cpp](examples/05_sys_process.cpp)
- **演示**：
  - `ProcessOptions`（`command_line`、`working_dir`、`capture_stdout`、`capture_stderr`）与 `ProcessResult`（`exit_code`、`out`、`err`）；
  - `sys::run`：捕获 stdout、捕获 stderr、退出码；
  - `sys::process::spawn` 返回进程 Handle，随后用自由函数 `sys::wait`、`sys::kill`、`sys::GetNative`、`sys::GetCapturedStdout`、`sys::GetCapturedStderr` 操作。
- **看点**：`spawn` 不捕获输出（`capture_*` 仅对 `run` 生效）；`kill(42)` 后 `wait()` 返回 42。
- **注意**：捕获的是原始字节，示例只打印 ASCII 输出；`cmd` 输出中文需自行按 `CP_OEMCP` 转码。

### 06 · `06_sys_registry.cpp` — 注册表

- **位置**：[docs/examples/06_sys_registry.cpp](examples/06_sys_registry.cpp)
- **演示**：
  - `sys::key::create` / `sys::key::open` 返回注册表 Handle；
  - 句柄自由函数：`sys::SetString` / `sys::GetString`、`sys::SetDword` / `sys::GetDword`、`sys::RemoveValue`；
  - `sys::RemoveSubkey`（删空子键）与 `sys::RemoveTree`（递归删子键树）；
  - `winpp::IsValid` 与 `sys::GetKeyNative`。
- **看点**：测试键为 `HKCU\Software\WinAPI++DocsExample`，示例结束时用 `RemoveTree` 清理整个测试键；**只写 HKCU**。
- **运行条件**：需要写 `HKEY_CURRENT_USER\Software` 的权限。受限沙箱可能返回「拒绝访问」（`code=5`），请在普通终端运行。

### 07 · `07_sys_env_time.cpp` — 环境变量与时间

- **位置**：[docs/examples/07_sys_env_time.cpp](examples/07_sys_env_time.cpp)
- **演示**：
  - `SetEnv` / `GetEnv` / `UnsetEnv` / `ExpandEnv`；
  - `NowLocal()` / `NowUtc()` / `NowUnixMillis()` / `FormatTime()`，以及 `SystemTime` 字段（`year`…`millisecond`）。
- **看点**：`UnsetEnv` 后再 `GetEnv` 返回错误码 203（`ERROR_ENVVAR_NOT_FOUND`）；`ExpandEnv("%WINPP_EXAMPLE_VAR%\\sub")` 展开 `%VAR%`。

### 08 · `08_ui_window_controls.cpp` — 窗口、控件、消息处理器

- **位置**：[docs/examples/08_ui_window_controls.cpp](examples/08_ui_window_controls.cpp)
- **演示**：
  - `EnableDpiAwareness()`、`WindowOptions`、返回窗口 Handle 的 `ui::window::create`；窗口操作 `ui::SetTitle`、`ui::show` / `ui::hide`、`ui::close`、`ui::run`、`ui::GetNative`、`winpp::IsValid`；
  - `ui::on` / `ui::off` 注册与注销消息处理器（回调收到 `winpp::handle`，`WM_TIMER` 自动关闭窗口）；
  - `button::create` / `edit::create` / `ListBox::create`（父窗口参数为 Handle，返回 result<handle>）；
  - 控件 Handle 自由函数：`ui::SetText` / `ui::GetText` / `ui::SetEnabled` / `ui::show` / `ui::hide` / `ui::GetNative`；
  - ListBox Handle 自由函数：`ui::AddItem` / `ui::GetCount` / `ui::GetItem` / `ui::SetSelection` / `ui::GetSelection`；
  - `ShowMessageBox`（仅 `--messagebox` 参数时调用）。
- **运行**：窗口显示约 2 秒后通过 `WM_TIMER` → `close()` 自动关闭。
- **交互示例**：`./build/08_ui_window_controls.exe --messagebox` 会先弹模态消息框，需要手动点掉。

### 09 · `09_ui_dpi_tray_clipboard.cpp` — DPI / 托盘 / 剪贴板

- **位置**：[docs/examples/09_ui_dpi_tray_clipboard.cpp](examples/09_ui_dpi_tray_clipboard.cpp)
- **演示**：
  - `EnableDpiAwareness()`、`GetWindowDpi()`（桌面与隐藏窗口）；
  - `TrayIcon::create(ownerHandle, ...)` 返回托盘 Handle，随后 `ui::IsTrayIconAdded` / `ui::SetTrayTooltip` / `ui::RemoveTrayIcon`（示例添加后立即移除）；
  - `ui::GetClipboardText` / `ui::SetClipboardText`。
- **运行**：默认只**读取**剪贴板文本。传 `--set-clipboard` 才会调用 `SetClipboardText` 写入示例文本，读回后恢复原文本（若原剪贴板没有文本则不恢复）。
- **注意**：托盘图标需要交互式桌面（Explorer）；没有 Explorer 的受限环境里 `add()` 会返回错误（示例会打印错误并继续）。

### 10 · `10_gdi_draw.cpp` — GDI 绘制与双缓冲

- **位置**：[docs/examples/10_gdi_draw.cpp](examples/10_gdi_draw.cpp)
- **演示**：
  - `DeviceContext` 工厂（返回 result<handle>）：`borrow`、`FromWindow`、`CreateCompatible`；查询 `gdi::GetDc`、`winpp::IsValid`、`winpp::close`；
  - 绘制自由函数：`gdi::FillRect`、`gdi::TextOut`、`gdi::TextRect`、`gdi::SetTextColor`、`gdi::SetBkMode`、`gdi::SetBkColor`、`gdi::DrawRectangle`、`gdi::DrawLine`、`gdi::DrawEllipse`；
  - `BackBuffer`：`create()` 返回 result<handle>，`gdi::flush(handle)`、`gdi::GetDc(handle)`；
  - GDI 对象：`MakePen()`、`MakeSolidBrush()`、`MakeFont()` 返回 result<handle>，`ObjectSelector(dcHandle, objHandle)`、`GetOld()`、`gdi::GetObject`。
- **看点**：`WM_PAINT` 中用 `BeginPaint` 的 HDC 创建 `BackBuffer`，借内存 DC 绘制，`flush()` 一次性 `BitBlt` 回目标 DC，避免闪烁。
- **运行**：窗口显示约 1.5 秒后自动关闭。

### 11 · `11_com_comptr.cpp` — COM 初始化与 ComPtr

- **位置**：[docs/examples/11_com_comptr.cpp](examples/11_com_comptr.cpp)
- **演示**：
  - `com::initialize()` / `com::uninitialize()`；
  - `com::create<IShellLinkW>(CLSID_ShellLink, IID_IShellLinkW)`；
  - `ComPtr`：`operator bool`、`operator->`、`get()`（`put()` 作为 QueryInterface 输出参数）、移动构造、`reset()`、`detach()`。
- **看点**：`ComPtr` 必须在 `com::uninitialize()` 之前释放；示例把所有 COM 对象放在内层作用域块中。`detach()` 之后由调用方手动 `Release()`。
- **运行**：仅创建 ShellLink 对象并设置/读取描述，不显示 UI。

### 12 · `12_ui_message_loop.cpp` — 全局消息循环

- **位置**：[docs/examples/12_ui_message_loop.cpp](examples/12_ui_message_loop.cpp)
- **演示**：`MessageLoop()` 全局消息循环；配合一个显示 1.5 秒后由 `WM_TIMER` 自动关闭的窗口。
- **看点**：与 `window::run()` 的区别是 `MessageLoop()` 不绑定某个窗口对象；收到 `WM_QUIT` 后返回 `msg.wParam`。

---

## 4. 按模块/函数查示例

| API.md 章节 | 模块 / 类型 | 函数 / 成员 | 示例 |
| --- | --- | --- | --- |
| §1 | compat | `WINPP_CXX_STD`、`WINPP_HAS_STRING_VIEW`、`WINPP_HAS_SPAN`、`WINPP_NODISCARD` | 03 |
| §1 | compat | `StringView`、`WStringView`、`span` | 03 |
| §2.1–2.2 | core | `error`（`code` / `context` / `message()`）、`FormatWin32Message`、`CaptureLastError`、`IsNotFound` / `IsAccessDenied` / `IsAlreadyExists` | 01 |
| §2.3–2.5 | core | `result<T>`、`result<void>`、`Ok`、`fail`、`HasValue`、`value`、`error`、`ValueOr`、`map`、`AndThen` | 01 |
| §2.6 | core | `WINPP_TRY`、`WINPP_TRY_VOID` | 01 |
| §2.7–2.8 | core | `BasicHandle`、`FileHandle`、`EventHandle`、`MutexHandle`、`FileTraits`、`EventTraits` 等别名与 traits | 02 |
| §2.9 | core | `ToUtf8`、`ToWide`、`WideString` | 02 |
| §3.1–3.3 | fs | `access`、`file`、`open` | 04 |
| §3.4 | fs | `join`、`GetFullPath`、`exists`、`remove`、`GetKnownFolder` | 04 |
| §4 | sys | `ProcessOptions`、`ProcessResult`、`run`、`process::spawn` / `wait` / `kill` | 05 |
| §5.1 | sys | `key::create` / `open`（返回 result<handle>）、`GetString` / `GetDword` / `SetString` / `SetDword`、`RemoveValue` / `RemoveSubkey` / `RemoveTree` | 06 |
| §5.2 | sys | `GetEnv`、`SetEnv`、`UnsetEnv`、`ExpandEnv` | 07 |
| §5.3 | sys | `SystemTime`、`NowLocal`、`NowUtc`、`NowUnixMillis`、`FormatTime` | 07 |
| §6.1–6.2 | ui | `WindowOptions`、`window::create`（result<handle>）与自由函数 `show` / `hide` / `close` / `SetTitle` / `on` / `off` / `run` | 08 |
| §6.3 | ui | `MessageLoop` | 12 |
| §6.4 | ui | `control`、`button`、`edit`、`ListBox` | 08 |
| §6.5 | ui | `ShowMessageBox` | 08（`--messagebox`） |
| §6.6 | ui | `EnableDpiAwareness`、`GetWindowDpi` | 09 |
| §6.7 | ui | `TrayIcon::create`、`RemoveTrayIcon` / `SetTrayTooltip` / `IsTrayIconAdded` | 09 |
| §6.8 | ui | `GetClipboardText`、`SetClipboardText` | 09（写剪贴板需 `--set-clipboard`） |
| §7.1 | gdi | `DeviceContext` 工厂（`borrow` / `FromWindow` / `CreateCompatible`）与 `GetDc` / 绘制自由函数 | 10 |
| §7.2 | gdi | `BackBuffer`（`create` 返回 Handle、`flush`、`GetDc`） | 10 |
| §7.3 | gdi | `MakePen`、`MakeSolidBrush`、`MakeFont`、`ObjectSelector`、`GetOld` | 10 |
| §8 | com | `initialize`、`uninitialize`、`create`、`ComPtr`（`get` / `put` / `reset` / `detach` / 移动 / `operator->` / `operator bool`） | 11 |

> 覆盖表列出示例实际调用的 API；其余接口（如 `BasicStringView::remove_prefix`、`span::size_bytes`、`WideString::str` 等）直接看 [API.md](API.md) 对应章节的定义即可。示例以展示常用调用路径为主，不追求每个重载都出现一次。

---

## 5. 本机验证记录（2026-12-24）

- **编译器**：MinGW-w64 g++ 15.3.0（RedPanda-C++ 自带）。
- **编译**：12 个示例 × 3 个标准（`-std=c++11` / `-std=c++17` / `-std=c++23`，`-Wall -Wextra`）共 **36 组全部通过，0 警告**；每个示例文件头里的 g++ 命令另外逐条验证通过。
- **运行**（C++17 构建）：
  - 退出码 0：01、02、03、04、05、07、08、09、10、11、12；
  - 03 在 C++11 / C++17 / C++23 下分别运行通过（C++11 用自研 `BasicStringView`/`span`，C++23 用 `std::string_view`/`std::span`）。
  - 06 在本次验证的 DSH 受限沙箱中返回「拒绝访问」（`HKCU\Software` 不可写）；示例逻辑本身正确，普通终端应可写。09 在同一沙箱中剪贴板读取成功，但托盘的 `add()` 返回拒绝访问（无 Explorer 交互桌面）。两者都属于受限运行环境的限制，不是 API 或示例代码错误。

---

## 6. 运行注意

1. **06 注册表示例**只写 `HKCU\Software\WinAPI++DocsExample`，结束时用 `RemoveTree` 清理。若运行中断可能残留该测试键，手动删除即可。
2. **08 `--messagebox`** 是模态消息框，必须手动关闭；不带参数时窗口约 2 秒自动关闭。
3. **09** 默认只读剪贴板；`--set-clipboard` 会临时覆盖剪贴板文本并在读回后恢复原文本。
4. **04** 在当前工作目录创建 `WinAPI++DocsExample.txt` 并在结束时删除；请确保当前目录可写（用 `cd` 切到仓库或任意可写目录后运行）。
5. **05** 使用系统自带的 `cmd`、`ping`；输出是原始字节，示例只比较/打印 ASCII 文本。
6. **08 / 10 / 12** 会弹出可见窗口并自动关闭，适合在交互式桌面运行验证；无桌面会话下窗口消息循环可能立即失败或没有显示。
7. **11** 所有 COM 对象必须在 `com::uninitialize()` 之前析构（示例用内层作用域）；`detach()` 返回的裸指针需要手动 `Release()`。
8. 中文输出：示例调用 `SetConsoleOutputCP(CP_UTF8)` 以适配 UTF-8 控制台；如果终端仍显示乱码，请切到 UTF-8 代码页或用重定向文件查看。
