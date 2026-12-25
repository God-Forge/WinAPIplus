# WinAPI++ API 示例索引（`docs/examples/`）

> 配套逐函数参考：[API.md](API.md) · 示例源码目录：`docs/examples/` · 最后更新：2026-12-25 · 共 33 个示例（每个模块至少 2 个）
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
  - 01 / 02 / 03 / 05 / 07 / 13 / 14 / 15 / 16 / 17 / 21 / 22 / 25 / 26 / 27 / 28 / 33：不需要额外系统库（kernel32 由 MinGW 默认链接）
  - 04：`-lshell32`
  - 06 / 18 / 19 / 20 / 23 / 24：`-ladvapi32`
  - 08 / 10 / 12 / 31：`-luser32 -lgdi32`
  - 09：`-luser32 -lshell32 -lgdi32`
  - 11 / 32：`-lole32 -loleaut32 -luuid`
  - 29 / 30：`-lws2_32`
  - 完整链接参数亦写在每个 `.cpp` 文件头注释中；配好 RedPanda autolink 后可省略 `-l...`。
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
| 13 | [13_compat_stringview_utf8.cpp](examples/13_compat_stringview_utf8.cpp) | compat：只读视图（§1.3） | `StringView`、`WStringView`、`WideString`、`span`、`WINPP_HAS_*` 宏 | 控制台 |
| 14 | [14_fs_read_write_error.cpp](examples/14_fs_read_write_error.cpp) | fs：错误路径与原始字节（§3） | `fs::open`、`write`、`ReadAll`、`ReadText`、`GetSize`、`GetFullPath`、`exists`、`remove`、缺失文件错误 | 当前目录临时文件 |
| 15 | [15_sys_process_timeout.cpp](examples/15_sys_process_timeout.cpp) | sys：进程超时/分离（§4） | `ProcessOptions::timeout_ms`、仅捕获 stdout、错误码 1460/87、`spawn`/`wait` | `ping` 在 200ms 后超时终止 |
| 16 | [16_sys_time_format.cpp](examples/16_sys_time_format.cpp) | sys：时间（§5.3） | `NowLocal`、`NowUtc`、`NowUnixMillis`、`FormatTime`、`SystemTime` 字段 | 控制台 |
| 17 | [17_sys_env_empty.cpp](examples/17_sys_env_empty.cpp) | sys：环境变量（§5.2） | `SetEnv`/`GetEnv`/`UnsetEnv`/`ExpandEnv`、空值与缺失（203） | 只改当前进程环境 |
| 18 | [18_sys_registry_types.cpp](examples/18_sys_registry_types.cpp) | sys：注册表（§5.1） | 类型不匹配错误、`RemoveValue`、`GetDword`、清理测试键 | **写 HKCU**，权限不足时正常退出 |
| 19 | [19_sys_service_query.cpp](examples/19_sys_service_query.cpp) | sys：服务（§5.4） | `OpenServiceManager`、`ServiceOpen`、`ServiceQueryStatus`、`ServiceQueryConfig` | 只读查询；打不开则跳过 |
| 20 | [20_sys_service_create_delete.cpp](examples/20_sys_service_create_delete.cpp) | sys：服务（§5.4） | `ServiceCreate`、`ServiceQueryStatus`、`ServiceDelete` | 需要管理员权限；否则跳过 |
| 21 | [21_sys_module_main.cpp](examples/21_sys_module_main.cpp) | sys：模块（§5.5） | `ModuleMain`、`ModuleOpen`、`ModulePath`、`ModuleGetNative` | 控制台 |
| 22 | [22_sys_module_load.cpp](examples/22_sys_module_load.cpp) | sys：模块（§5.5） | `ModuleLoad`/`ModuleLoadEx`、`ModuleSymbol`、FARPROC 调用、缺失模块/符号错误 | 加载 `kernel32.dll` |
| 23 | [23_sys_token_query.cpp](examples/23_sys_token_query.cpp) | sys：令牌（§5.7） | `TokenOpenProcess`、`TokenElevated`、`TokenUserSid`、`TokenQuery`、`TokenPrivilegeValue`、`TokenHasPrivilege` | 控制台 |
| 24 | [24_sys_token_duplicate.cpp](examples/24_sys_token_duplicate.cpp) | sys：令牌（§5.7） | `TokenDuplicate`、`TokenImpersonate`、`TokenOpenThread`、`TokenRevertToSelf` | 成功模拟后立即恢复 |
| 25 | [25_mem_virtual_alloc.cpp](examples/25_mem_virtual_alloc.cpp) | mem：内存（§5.6） | `mem::alloc`、`GetPointer`/`GetSize`、`protect`、`query`、`GetStatus`、`PageSize`/`AllocationGranularity` | 控制台，自动释放 |
| 26 | [26_mem_heap_alloc.cpp](examples/26_mem_heap_alloc.cpp) | mem：内存（§5.6） | `AllocHeap`（`HEAP_ZERO_MEMORY`）、清零验证、堆块 `protect` 拒绝（87）、零大小错误 | 控制台，自动释放 |
| 27 | [27_io_sync_file.cpp](examples/27_io_sync_file.cpp) | io：同步流（§9） | `SyncFileOutStream`/`SyncFileInStream`、`Write`/`WriteAll`/`Flush`/`Read`/`ReadAll` | 当前目录临时文件 |
| 28 | [28_io_async_flush.cpp](examples/28_io_async_flush.cpp) | io：异步流与队列屏障（§9） | `AsyncFileOutStream`/`AsyncFileInStream`、`WriteAsync`/`ReadAsync`/`ReadAllAsync`、`Stream::flush`、`IoTask` | 当前目录临时文件 |
| 29 | [29_net_resolve.cpp](examples/29_net_resolve.cpp) | net：DNS/端点（§10） | `ResolveHost`、`EndpointFamily`/`EndpointPort`/`EndpointHost`、错误路径 | 控制台 |
| 30 | [30_net_tcp_loopback.cpp](examples/30_net_tcp_loopback.cpp) | net：TCP（§10） | `OpenSocket`、`BindSocket`、`ListenSocket`、`ConnectSocket`、`AcceptSocket`、`SendAllSocket`/`SendSocket`、`ReceiveSocket`、`ShutdownSocket` | 回环 127.0.0.1 临时端口 |
| 31 | [31_gdi_shapes.cpp](examples/31_gdi_shapes.cpp) | gdi：离屏形状/文本（§7） | `DeviceContext`、`BackBuffer`、`MakeSolidBrush`/`MakePen`/`MakeFont`、`ObjectSelector`、`FillRect`、`DrawRectangle`/`DrawLine`/`DrawEllipse`、`TextOut` | 离屏内存 DC，不弹窗 |
| 32 | [32_com_shell_link_persist.cpp](examples/32_com_shell_link_persist.cpp) | com：ShellLink 持久化（§8） | `com::initialize`、`com::create`、`ComPtr`、`QueryInterface`、`IPersistFile::Save`/`Load` | 当前目录临时 `.lnk`，结束删除 |
| 33 | [33_core_string.cpp](examples/33_core_string.cpp) | core：自有 String（§2.9） | `winpp::String` UTF-8/SSO、`size`/`CodePointCount`/`IsValidUtf8`/`substr`/`find`/`compare`/`to_string`、`StringView`、移动语义 | 控制台 |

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

### 13 · `13_compat_stringview_utf8.cpp` — StringView / WStringView / span

- **位置**：[docs/examples/13_compat_stringview_utf8.cpp](examples/13_compat_stringview_utf8.cpp)
- **演示**：`StringView::substr/find/compare`、`WStringView`、`WideString`、`span<T>(ptr, len)`、`WINPP_CXX_STD`/`WINPP_HAS_STRING_VIEW`/`WINPP_HAS_SPAN`。
- **看点**：同一份代码可在 C++11/17/23 编译（C++11 使用自研 `BasicStringView`/`span` 垫片）。

### 14 · `14_fs_read_write_error.cpp` — 文件大小/原始字节/缺失错误

- **位置**：[docs/examples/14_fs_read_write_error.cpp](examples/14_fs_read_write_error.cpp)
- **演示**：`fs::open`、`fs::write`、`ReadAll`、`ReadText`、`GetSize`、`GetFullPath`、`exists`/`remove`；不存在文件返回 code 2。
- **注意**：在当前目录创建并删除 `WinAPI++DocsExample2.bin`。

### 15 · `15_sys_process_timeout.cpp` — 输出分离、超时与异步 spawn

- **位置**：[docs/examples/15_sys_process_timeout.cpp](examples/15_sys_process_timeout.cpp)
- **演示**：仅 `capture_stdout` 时 stderr 不混入 out；`timeout_ms=200` 超时终止 `ping` 返回 1460；空命令行返回 87；`process::spawn` + `wait` 返回退出码。
- **运行**：子进程为 `cmd`/`ping`，约 200ms 后自动结束。

### 16 · `16_sys_time_format.cpp` — 时间与时间戳

- **位置**：[docs/examples/16_sys_time_format.cpp](examples/16_sys_time_format.cpp)
- **演示**：`NowLocal` / `NowUtc` / `FormatTime` / `NowUnixMillis` 与 `SystemTime` 字段（`year`…`millisecond`）。

### 17 · `17_sys_env_empty.cpp` — 环境变量空值与展开

- **位置**：[docs/examples/17_sys_env_empty.cpp](examples/17_sys_env_empty.cpp)
- **演示**：`SetEnv` 空串后 `GetEnv` 成功返回空字符串；`ExpandEnv("%WINPP_DOC_BASE%\sub")`；`UnsetEnv` 后 `GetEnv` 返回 203。

### 18 · `18_sys_registry_types.cpp` — 注册表类型错误与清理

- **位置**：[docs/examples/18_sys_registry_types.cpp](examples/18_sys_registry_types.cpp)
- **演示**：写入 `Name`（字符串）、`Count`（DWORD）、`Zero`；用 `GetString` 读取 DWORD 值得到自有错误类别错误；`RemoveValue` 后查询失败；`RemoveTree` 清理 `HKCU\Software\WinAPI++DocsExampleTypes`。
- **权限**：仅写 HKCU；拒绝访问时正常退出。

### 19 · `19_sys_service_query.cpp` — 服务状态/配置查询

- **位置**：[docs/examples/19_sys_service_query.cpp](examples/19_sys_service_query.cpp)
- **演示**：`OpenServiceManager(SC_MANAGER_CONNECT)`、`ServiceOpen("EventLog" 或 "Dnscache")`、`ServiceQueryStatus`（state/process_id/exit code）、`ServiceQueryConfig`（binary/display/account/start）。
- **权限**：只读；打开失败时打印并正常退出。

### 20 · `20_sys_service_create_delete.cpp` — 创建并删除临时服务

- **位置**：[docs/examples/20_sys_service_create_delete.cpp](examples/20_sys_service_create_delete.cpp)
- **演示**：`ServiceCreate(WinAPPDocsExampleSvc)` → `ServiceQueryStatus`（应为 stopped）→ `ServiceDelete`。
- **权限**：需要管理员权限；失败时打印错误码并正常跳过。若运行中断可能残留同名服务，可在服务管理器手动删除。

### 21 · `21_sys_module_main.cpp` — 主模块与路径

- **位置**：[docs/examples/21_sys_module_main.cpp](examples/21_sys_module_main.cpp)
- **演示**：`ModuleMain`、`ModuleGetNative`、`ModulePath`、`ModuleOpen("kernel32.dll")`（非拥有）。

### 22 · `22_sys_module_load.cpp` — 加载 DLL 与调用导出符号

- **位置**：[docs/examples/22_sys_module_load.cpp](examples/22_sys_module_load.cpp)
- **演示**：`ModuleLoad("kernel32.dll")`、`ModuleSymbol("GetCurrentProcessId")` 经 `FARPROC` 调用并对比 `GetCurrentProcessId()`；缺失符号/模块错误；`ModuleLoadEx`；最后 `close` 释放模块引用。

### 23 · `23_sys_token_query.cpp` — 令牌查询

- **位置**：[docs/examples/23_sys_token_query.cpp](examples/23_sys_token_query.cpp)
- **演示**：`TokenOpenProcess(TOKEN_QUERY)`、`TokenElevated`、`TokenUserSid`、`TokenPrivilegeValue("SeDebugPrivilege")`、`TokenHasPrivilege`、`TokenQuery(TokenUser)` 原始缓冲大小。
- **注意**：权限是否启用/是否提权取决于当前进程令牌。

### 24 · `24_sys_token_duplicate.cpp` — 复制并模拟令牌

- **位置**：[docs/examples/24_sys_token_duplicate.cpp](examples/24_sys_token_duplicate.cpp)
- **演示**：`TokenDuplicate(TOKEN_ALL_ACCESS, impersonation)` → `TokenImpersonate` → `TokenOpenThread`（此时能打开线程模拟令牌）→ `TokenRevertToSelf`。
- **注意**：模拟成功才查询线程令牌；最后一定恢复。

### 25 · `25_mem_virtual_alloc.cpp` — VirtualAlloc 区域与保护/查询

- **位置**：[docs/examples/25_mem_virtual_alloc.cpp](examples/25_mem_virtual_alloc.cpp)
- **演示**：`mem::alloc(4096)`、`GetPointer`/`GetSize`、写入字节、`protect(read_only)` 返回旧保护、`query`（base/region/state/protect）、恢复 `read_write`、`GetStatus`、`PageSize`/`AllocationGranularity`。

### 26 · `26_mem_heap_alloc.cpp` — 进程堆分配

- **位置**：[docs/examples/26_mem_heap_alloc.cpp](examples/26_mem_heap_alloc.cpp)
- **演示**：`AllocHeap(256, HEAP_ZERO_MEMORY)` 清零验证、写入、`protect` 对堆块返回 87、`AllocHeap(0)` 返回 87、RAII 释放。

### 27 · `27_io_sync_file.cpp` — 同步文件流

- **位置**：[docs/examples/27_io_sync_file.cpp](examples/27_io_sync_file.cpp)
- **演示**：`SyncFileOutStream` 的 `Write`/`WriteAll`/`Flush`；关闭后重新打开，用 `SyncFileInStream::Read(6)` 与 `ReadAll` 读取。
- **注意**：当前目录创建并删除 `WinAPI++DocsExampleIO1.txt`。

### 28 · `28_io_async_flush.cpp` — 异步文件流与 `Stream::flush`

- **位置**：[docs/examples/28_io_async_flush.cpp](examples/28_io_async_flush.cpp)
- **演示**：`AsyncFileOutStream::WriteAsync` 提交两个任务后调用 `Stream::flush()`，返回时两任务均 `IsReady()`；`Wait()` 取结果；`AsyncFileInStream::ReadAsync(6)` + `ReadAllAsync()` 后 `flush()` 再等待结果。
- **看点**：`flush()` 只等待队列屏障之前的任务，不产生 I/O，区别于 `OutStream::Flush()`（文件落盘）。

### 29 · `29_net_resolve.cpp` — DNS 解析与 Endpoint

- **位置**：[docs/examples/29_net_resolve.cpp](examples/29_net_resolve.cpp)
- **演示**：`ResolveHost("localhost", 80)` 打印前 3 个端点的 family/port/host；不存在域名错误；默认 `Endpoint` 无效及 `EndpointHost` 失败。
- **注意**：需要 `-lws2_32`，自动 WSAStartup/WSACleanup。

### 30 · `30_net_tcp_loopback.cpp` — TCP 回环收发

- **位置**：[docs/examples/30_net_tcp_loopback.cpp](examples/30_net_tcp_loopback.cpp)
- **演示**：监听 `127.0.0.1:0`、查询临时端口、连接/接受、`SendAllSocket`/`ReceiveSocket` 收发 ping/pong、`ShutdownSocket` 与 RAII 关闭。

### 31 · `31_gdi_shapes.cpp` — 离屏 GDI 形状与文本

- **位置**：[docs/examples/31_gdi_shapes.cpp](examples/31_gdi_shapes.cpp)
- **演示**：屏幕 DC → 兼容内存 DC → `BackBuffer::create(memHandle, 220, 140)`；用 `GetDc`+`DeviceContext::borrow` 取得绘制 DC；画刷填充、`ObjectSelector` 选入画笔/字体、矩形/直线/椭圆/文本；`flush` 到内存 DC。
- **注意**：不创建窗口，纯离屏验证绘制 API。

### 32 · `32_com_shell_link_persist.cpp` — ShellLink 保存并重载

- **位置**：[docs/examples/32_com_shell_link_persist.cpp](examples/32_com_shell_link_persist.cpp)
- **演示**：`com::initialize`、`com::create<IShellLinkW>`、设置描述与参数、`QueryInterface(IPersistFile)`、`Save` 到临时 `.lnk`、重新创建对象并 `Load` 读回描述与参数。
- **注意**：所有 `ComPtr` 在 `uninitialize()` 前析构；结束删除 `WinAPI++DocsExampleLink.lnk`。

### 33 · `33_core_string.cpp` — 自有 String

- **位置**：[docs/examples/33_core_string.cpp](examples/33_core_string.cpp)
- **演示**：`winpp::String` 的 `size`/`CodePointCount`/`IsValidUtf8`/`substr`/`find`/`compare`/`to_string`、`StringView` 隐式转换、与 `std::string` 比较、拷贝/移动语义。
- **看点**：UTF-8 字节数 17、码点数 11，验证 `size()` 字节与 `CodePointCount()` 码点的区别。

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

| §1 | compat | `StringView`、`WStringView`、`WideString`、`span`、配置宏 | 03 / 13 |
| §2.9 | core | `winpp::String`（UTF-8/SSO/`CodePointCount`/`IsValidUtf8`/`substr`/`find`/`compare`/`to_string`） | 02 / 33 |
| §3 | fs | `ReadAll` / `ReadText` / `GetSize` / `write`、缺失文件错误、`GetFullPath` / `remove` | 04 / 14 |
| §4 | sys | `timeout_ms`、stderr 分离、空命令行 87、`spawn` / `wait` | 05 / 15 |
| §5.1 | sys | 类型不匹配错误、`RemoveValue`、注册表清理 | 06 / 18 |
| §5.2 | sys | 空值环境变量、`ExpandEnv`、缺失 203 | 07 / 17 |
| §5.3 | sys | `NowLocal` / `NowUtc` / `FormatTime` / `NowUnixMillis` | 07 / 16 |
| §5.4 | sys | `OpenServiceManager`、`ServiceOpen`、`ServiceQueryStatus` / `ServiceQueryConfig`、`ServiceCreate` / `ServiceDelete` | 19 / 20 |
| §5.5 | sys | `ModuleMain` / `ModuleOpen` / `ModulePath` / `ModuleGetNative`、`ModuleLoad` / `ModuleLoadEx` / `ModuleSymbol` | 21 / 22 |
| §5.6 | mem | `alloc` / `AllocHeap` / `GetPointer` / `GetSize` / `protect` / `query` / `GetStatus` / `PageSize` | 25 / 26 |
| §5.7 | sys | `TokenOpenProcess` / `TokenOpenThread` / `TokenDuplicate` / `TokenQuery` / `TokenElevated` / `TokenUserSid` / 权限 / 模拟 | 23 / 24 |
| §7 | gdi | 离屏内存 DC + `BackBuffer` + `ObjectSelector` + 形状/文本绘制 | 10 / 31 |
| §8 | com | `ComPtr`、`QueryInterface`、`IPersistFile::Save` / `Load` | 11 / 32 |
| §9 | io | 同步 File 流、异步 File 流、`IoTask`、`Stream::flush` | 27 / 28 |
| §10 | net | `ResolveHost`、`Endpoint`、TCP 回环收发、套接字选项与错误路径 | 29 / 30 |

> 覆盖表列出示例实际调用的 API；其余接口（如 `BasicStringView::remove_prefix`、`span::size_bytes`、`WideString::str` 等）直接看 [API.md](API.md) 对应章节的定义即可。示例以展示常用调用路径为主，不追求每个重载都出现一次。

---

## 5. 本机验证记录（2026-12-25）

- **编译器**：MinGW-w64 g++ 15.3.0（RedPanda-C++ 自带）。
- **编译**：33 个示例（`-std=c++17 -Wall -Wextra -I include -DWINPP_HEADER_ONLY`）**33 / 33 通过，0 警告**；链接库按 §1 分类传入（含 `-lws2_32` 等）。
- **运行**：33 / 33 返回码 0。
  - 06 / 18 注册表：受限环境中权限不足时会打印跳过信息并返回 0；可写环境会清理测试键。
  - 19 服务查询、20 服务创建：无权限时优雅打印并返回 0；20 有管理员权限时创建后立即删除 `WinAPPDocsExampleSvc`。
  - 23 / 24 令牌：当前受限令牌中 `TokenElevated` 为 false、部分权限无法重新启用（原始 `AdjustTokenPrivileges` 行为一致）；示例依旧读取/打印实际状态并正确恢复模拟。
  - 30 网络：127.0.0.1 回环连接成功；29 DNS 解析 localhost 成功。
  - 31 GDI：纯离屏内存 DC/BackBuffer 绘制，不依赖可见桌面。
  - 32 COM：创建/保存 `.lnk` 并重新加载验证，结束删除临时文件。
- **说明**：早期 12 个示例曾验证 C++11/17/23 三标准 × `-Wall -Wextra`；本轮新增示例以 C++17 编译和运行验证为主，覆盖当前各模块功能点。

## 6. 运行注意

1. **06 注册表示例**只写 `HKCU\Software\WinAPI++DocsExample`，结束时用 `RemoveTree` 清理。若运行中断可能残留该测试键，手动删除即可。
2. **08 `--messagebox`** 是模态消息框，必须手动关闭；不带参数时窗口约 2 秒自动关闭。
3. **09** 默认只读剪贴板；`--set-clipboard` 会临时覆盖剪贴板文本并在读回后恢复原文本。
4. **04** 在当前工作目录创建 `WinAPI++DocsExample.txt` 并在结束时删除；请确保当前目录可写（用 `cd` 切到仓库或任意可写目录后运行）。
5. **05** 使用系统自带的 `cmd`、`ping`；输出是原始字节，示例只比较/打印 ASCII 文本。
6. **08 / 10 / 12** 会弹出可见窗口并自动关闭，适合在交互式桌面运行验证；无桌面会话下窗口消息循环可能立即失败或没有显示。
7. **11** 所有 COM 对象必须在 `com::uninitialize()` 之前析构（示例用内层作用域）；`detach()` 返回的裸指针需要手动 `Release()`。
8. 中文输出：示例调用 `SetConsoleOutputCP(CP_UTF8)` 以适配 UTF-8 控制台；如果终端仍显示乱码，请切到 UTF-8 代码页或用重定向文件查看。
9. **20** 需要管理员权限创建/删除服务；失败会自动跳过，不会残留服务（若进程被强杀可能残留 `WinAPPDocsExampleSvc`）。
10. **24** 模拟令牌期间请勿跨线程长期持有；示例在 `TokenImpersonate` 成功后立即 `TokenRevertToSelf`。
11. **29 / 30** 需要链接 `ws2_32`（或 RedPanda autolink）；30 使用本机 127.0.0.1 回环临时端口，不需要外网。
12. **27 / 28** 在当前目录创建并删除 `WinAPI++DocsExampleIO1.txt` / `WinAPI++DocsExampleIO2.txt`；28 的 `flush()` 只等待队列屏障前的任务，不刷新磁盘（需要落盘请调用 `Flush()`/`FlushAsync()`）。
13. **31** 离屏 GDI 示例不需要窗口；**32** 在当前目录创建并删除 `WinAPI++DocsExampleLink.lnk`，需 `-lole32 -loleaut32 -luuid`。
