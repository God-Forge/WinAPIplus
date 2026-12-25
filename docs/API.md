# WinAPI++ API 文档（逐函数参考）

> 版本：v1.0.0（统一 Handle 架构 + 服务 API + 自有 String）· 覆盖 M0–M7 已实现接口 · 最后更新：2026-12-24
>
> 本文是**逐函数参考**：每个公开函数都给出参数、返回值、作用与位置。
> 按主题阅读的综述见根目录 [api_Interface.md](../api_Interface.md)；设计动机见 [Plan0.md](../Plan0.md)。
>
> **注意**：本版已按统一 Handle 机制更新：资源工厂返回 `result<handle>`，具体操作由命名空间自由函数接收 `handle`；命名规范为单单词小写、多词大驼峰。
> **统一 Handle**：`winpp::handle`（别名 `Handle`）仅含 `HandleID` 与 `kind` 字段，资源由内部句柄表管理（RAII、引用计数、复用池、类型核对）；详见 §2.10。

> **单文件版**：根目录 `WinAPIplus.h` 合并了全部公共头与 `detail/*.inl`，强制 header-only，可直接拷贝到任意目录 `#include "WinAPIplus.h"` 使用（MinGW C++11/17/23、MSVC C++17），API 与 `include/winpp/winpp.hpp` 完全一致。修改库后运行 `python scripts/gen_single_header.py` 重新生成。
>
> **示例**：按模块整理的 33 个可编译示例见 [APIExamples.md](APIExamples.md)，源码位于 `docs/examples/`（每个文件是独立控制台程序，编译命令见文件头；每个模块至少 2 个示例）；本文 §0.7 是示例索引，各章开头也给出了对应示例链接。

---

## 0. 阅读约定

### 0.1 位置标注

所有「位置」写成 `路径:行号`，路径相对于仓库根目录，行号是**该函数签名所在行**：

- 只在头文件里内联实现（如 `ComPtr`、GDI、窗口层）= 只有一个位置。
- 声明与实现分离（如 `fs::open`）= 标为 `头文件:行（声明）· detail/xx.inl:行（实现）`。
- 宏与结构体字段也按同样方式标注，便于直接跳到定义。

### 0.2 签名约定

| 写法 | 含义 |
| --- | --- |
| `WINPP_API` | 静态库/header-only 为空；DLL 下为 `__declspec(dllexport/dllimport)` |
| `WINPP_INLINE` | header-only 下为 `inline`，库模式下为空 |
| `WINPP_NODISCARD` | C++17 起是 `[[nodiscard]]`，GCC/Clang 旧标准用 `warn_unused_result` |
| `StringView` / `WStringView` | UTF-8 / UTF-16 只读视图；C++17+ 别名到 `std::string_view`，C++11/14 为自研垫片 |
| `result<T>` | `winpp::result<T>`，成功持值、失败持 `winpp::error`，**不抛异常** |

### 0.3 统一的错误模型

所有可能失败的操作返回 `result<T>`：

```cpp
auto r = winpp::fs::open("a.txt", winpp::fs::access::read);
if (!r) {                                  // operator bool 判断成败
    std::printf("%s\n", r.error().message().c_str());
    return 1;
}
auto& file = r.value();                    // 成功分支取值
```

失败时调用 `value()` 会 `std::terminate()`；`error::message()` 是延迟格式化，只有真正调用才查系统消息表。

### 0.4 模块地图

| 头文件 | 命名空间 | 内容 |
| --- | --- | --- |
| `<winpp/compat/config.hpp>` | — | 标准检测宏 |
| `<winpp/compat/export.hpp>` | — | 导出/内联宏、分发形态自动判定 |
| `<winpp/compat/shims.hpp>` | `winpp` | `StringView` / `span` 垫片、`WINPP_NODISCARD` |
| `<winpp/core/error.hpp>` | `winpp` | `error`、`FormatWin32Message`、`CaptureLastError` |
| `<winpp/core/result.hpp>` | `winpp` | `result<T>`、`Ok`、`fail` |
| `<winpp/core/check.hpp>` | — | `WINPP_TRY` / `WINPP_TRY_VOID` |
| `<winpp/core/handle.hpp>` | `winpp` | `BasicHandle<Traits>` |
| `<winpp/core/traits.hpp>` | `winpp` | 句柄 traits 与别名 |
| `<winpp/core/string.hpp>` | `winpp` | UTF-8 ↔ UTF-16 转换 |
| `<winpp/fs/file.hpp>` | `winpp::fs` | `file`、`open` |
| `<winpp/fs/path.hpp>` | `winpp::fs` | 路径工具 |
| `<winpp/sys/process.hpp>` | `winpp::sys` | `run`、`process` |
| `<winpp/sys/registry.hpp>` | `winpp::sys` | `key`（注册表） |
| `<winpp/sys/env.hpp>` | `winpp::sys` | 环境变量 |
| `<winpp/sys/time.hpp>` | `winpp::sys` | 时间 |
| `<winpp/ui/window.hpp>` | `winpp::ui` | `window`、`MessageLoop` |
| `<winpp/ui/controls.hpp>` | `winpp::ui` | `button` / `edit` / `ListBox` |
| `<winpp/ui/dialog.hpp>` | `winpp::ui` | `ShowMessageBox` |
| `<winpp/ui/dpi.hpp>` | `winpp::ui` | DPI 感知 |
| `<winpp/ui/tray.hpp>` | `winpp::ui` | `TrayIcon` |
| `<winpp/ui/clipboard.hpp>` | `winpp::ui` | 剪贴板 |
| `<winpp/gdi/dc.hpp>` | `winpp::gdi` | `DeviceContext`、`BackBuffer` |
| `<winpp/gdi/objects.hpp>` | `winpp::gdi` | `pen` / `brush` / `font`、`ObjectSelector` |
| `<winpp/com/com_ptr.hpp>` | `winpp::com` | `ComPtr`、`initialize` |
| `<winpp/winpp.hpp>` | — | 总入口，包含上述全部 |

### 0.5 文档范围

- 本文只收录**公共 API**（头文件中可见、用户可调用的函数、成员、宏、字段）。
- `winpp::sys::detail` / `winpp::ui::detail` / `winpp::detail` 下的内部辅助函数（如 `make_pipe`、`drain`、`close_quietly`、`from_systemtime`、`window_class_name`）属于实现细节，不保证接口稳定，故不单列。
- 已实现但未在本文出现的接口，说明它不属于公共 API 或尚未通过测试；规划中的接口见 [Plan0.md](../Plan0.md)。

### 0.6 命名迁移对照（旧版 → 当前）

Plan0 §7 统一为「大驼峰 + 匈牙利式」。下表列出主要改名，方便旧代码迁移：

| 旧名（v0.1 之前） | 当前名 |
| --- | --- |
| `winpp::error` | `winpp::error` |
| `error::code` / `sys` / `context` | `error::code` / `Sys` / `context` |
| `format_message()` | `FormatWin32Message()` |
| `last_error()` | `CaptureLastError()` |
| `is_not_found` / `is_access_denied` / `is_already_exists` | `IsNotFound` / `IsAccessDenied` / `IsAlreadyExists` |
| `result::has_value` / `value` / `error` / `value_or` / `and_then` | `HasValue` / `value` / `error` / `ValueOr` / `AndThen`（`map` 未改名） |
| `ok()` / `fail()` | `Ok()` / `fail()` |
| `basic_handle` | `BasicHandle` |
| `valid` / `get` / `release` / `reset`（句柄） | `IsValid` / `get` / `release` / `reset` |
| `file_traits` 等 traits | `FileTraits` 等 |
| `file_handle` 等别名 | `FileHandle` 等 |
| `to_utf8` / `to_wide` / `wide_string` | `ToUtf8` / `ToWide` / `WideString` |
| `string_view` / `wstring_view` | `StringView` / `WStringView` |
| `fs::file` / `fs::open` | `fs::file` / `fs::open` |
| `read_text` / `read_all` / `write` / `size`（file） | `ReadText` / `ReadAll` / `write` / `GetSize` |
| `join` / `full_path` / `exists` / `remove` / `known_folder` | `join` / `GetFullPath` / `exists` / `remove` / `GetKnownFolder` |
| `sys::run` / `sys::process` | `sys::run` / `sys::process` |
| `process_options` / `process_result` | `ProcessOptions` / `ProcessResult`（字段名未变） |
| `spawn` / `wait` / `kill` / `captured_stdout` / `captured_stderr` | `spawn` / `wait` / `kill` / `GetCapturedStdout` / `GetCapturedStderr` |
| `sys::key` | `sys::key` |
| `get_string` / `get_dword` / `set_string` / `set_dword` | `GetString` / `GetDword` / `SetString` / `SetDword` |
| `remove_value` / `remove_subkey` / `remove_tree` | `RemoveValue` / `RemoveSubkey` / `RemoveTree` |
| `get_env` / `set_env` / `unset_env` / `expand_env` | `GetEnv` / `SetEnv` / `UnsetEnv` / `ExpandEnv` |
| `system_time` | `SystemTime`（字段名未变） |
| `local_time` / `utc_time` / `now_unix_ms` / `format_time` | `NowLocal` / `NowUtc` / `NowUnixMillis` / `FormatTime` |
| `window_options` / `window` / `message_loop` | `WindowOptions` / `window` / `MessageLoop` |
| `window::create` / `valid` / `native` / `show` / `hide` / `close` / `set_title` | `create` / `IsValid` / `GetNative` / `show` / `hide` / `close` / `SetTitle` |
| `on` / `off` / `run`（window） | `on` / `off` / `run` |
| `control` / `button` / `edit` / `listbox` | `control` / `button` / `edit` / `ListBox` |
| `set_text` / `text` / `enable`（control） | `SetText` / `GetText` / `SetEnabled` |
| `add_item` / `count` / `item` / `selection` / `set_selection` | `AddItem` / `GetCount` / `GetItem` / `GetSelection` / `SetSelection` |
| `message_box` | `ShowMessageBox` |
| `enable_dpi_awareness` / `dpi_for_window` | `EnableDpiAwareness` / `GetWindowDpi` |
| `tray_icon` | `TrayIcon`（`add` 仍是小写；`remove` → `remove`，`set_tooltip` → `SetTooltip`，`added` → `IsAdded`） |
| `clipboard_text` / `set_clipboard_text` | `GetClipboardText` / `SetClipboardText` |
| `gdi::dc` / `gdi::back_buffer` | `gdi::DeviceContext` / `gdi::BackBuffer` |
| `borrow` / `from_window` / `create_compatible` / `release` | `borrow` / `FromWindow` / `CreateCompatible` / `release` |
| `fill_rect` / `text_out` / `text_rect` | `FillRect` / `TextOut` / `TextRect` |
| `set_text_color` / `set_bk_mode` / `set_bk_color` | `SetTextColor` / `SetBkMode` / `SetBkColor` |
| `rectangle` / `line` / `ellipse` | `DrawRectangle` / `DrawLine` / `DrawEllipse` |
| `back_buffer::create` / `flush` | `BackBuffer::create` / `flush` |
| `gdi::pen` / `brush` / `font` | `gdi::pen` / `brush` / `font` |
| `create_pen` / `create_solid_brush` / `create_font` | `MakePen` / `MakeSolidBrush` / `MakeFont` |
| `object_selector` / `old` | `ObjectSelector` / `GetOld` |
| `com::com_ptr` / `com_ptr::create` | `com::ComPtr` / `com::create` |
| `com::initialize` / `uninitialize` | `com::initialize` / `uninitialize` |
| `com_ptr::get` / `put` / `reset` / `detach` | `get` / `put` / `reset` / `detach` |

> 已知保留的旧写法（按当前源码如实记录）：`fs::access` 类型名仍为小写、枚举值 `read_write` 仍为下划线；`ProcessOptions` / `ProcessResult` / `WindowOptions` / `SystemTime` 的字段名仍为下划线；`error::message()`、`result::map`、`TrayIcon::add`、`WideString::c_str` / `str` 仍为小写。

### 0.7 示例索引

完整示例说明、编译方式和逐函数覆盖表见 [APIExamples.md](APIExamples.md)；示例源码在 `docs/examples/`。

| 示例文件 | API 章节 | 演示内容 |
| --- | --- | --- |
| [01_core_error_result.cpp](examples/01_core_error_result.cpp) | §2.1–2.6 | `error`、`result<T>`、`result<void>`、`Ok` / `fail`、`map` / `AndThen` / `ValueOr`、`WINPP_TRY` / `WINPP_TRY_VOID` |
| [02_core_handle_string.cpp](examples/02_core_handle_string.cpp) | §2.7–2.9 | `BasicHandle`、traits 与别名、`ToUtf8` / `ToWide` / `WideString` |
| [03_compat_shims.cpp](examples/03_compat_shims.cpp) | §1 | `StringView` / `WStringView` / `span`、标准检测与特性宏 |
| [04_fs_file_path.cpp](examples/04_fs_file_path.cpp) | §3 | `fs::open`、`file` 读写与大小、`join`、`GetFullPath`、`exists`、`remove`、`GetKnownFolder` |
| [05_sys_process.cpp](examples/05_sys_process.cpp) | §4 | `sys::run` 捕获输出、`process::spawn` / `wait` / `kill` |
| [06_sys_registry.cpp](examples/06_sys_registry.cpp) | §5.1 | `sys::key` 创建/打开、读写字符串与 DWORD、删除值与子键树 |
| [07_sys_env_time.cpp](examples/07_sys_env_time.cpp) | §5.2–5.3 | 环境变量读写与展开、本地/UTC 时间、Unix 毫秒时间戳、格式化 |
| [08_ui_window_controls.cpp](examples/08_ui_window_controls.cpp) | §6.1–6.5 | `window`、`button` / `edit` / `ListBox`、消息处理器、`ShowMessageBox`（`--messagebox`） |
| [09_ui_dpi_tray_clipboard.cpp](examples/09_ui_dpi_tray_clipboard.cpp) | §6.6–6.8 | DPI 感知与查询、`TrayIcon`、剪贴板读写（写操作需 `--set-clipboard`） |
| [10_gdi_draw.cpp](examples/10_gdi_draw.cpp) | §7 | `DeviceContext`、`BackBuffer` 双缓冲、`MakePen` / `MakeSolidBrush` / `MakeFont`、`ObjectSelector` |
| [11_com_comptr.cpp](examples/11_com_comptr.cpp) | §8 | `com::initialize` / `uninitialize` / `create`、`ComPtr` 使用与释放顺序 |
| [12_ui_message_loop.cpp](examples/12_ui_message_loop.cpp) | §6.3 | 全局消息循环 `MessageLoop()` |
| [13_compat_stringview_utf8.cpp](examples/13_compat_stringview_utf8.cpp) | §1 | `StringView` 切片/查找/比较、`WStringView`、`span`、配置宏 |
| [14_fs_read_write_error.cpp](examples/14_fs_read_write_error.cpp) | §3 | 文件读写、`ReadAll` / `ReadText` / `GetSize`、缺失文件错误、清理 |
| [15_sys_process_timeout.cpp](examples/15_sys_process_timeout.cpp) | §4 | stderr 分离、`timeout_ms` 超时 1460、空命令行 87、`spawn` / `wait` |
| [16_sys_time_format.cpp](examples/16_sys_time_format.cpp) | §5.3 | 本地/UTC 时间、时间戳、`FormatTime`、`SystemTime` 字段 |
| [17_sys_env_empty.cpp](examples/17_sys_env_empty.cpp) | §5.2 | 环境变量空值、展开、Unset、缺失错误 203 |
| [18_sys_registry_types.cpp](examples/18_sys_registry_types.cpp) | §5.1 | 注册表类型不匹配、`RemoveValue`、`RemoveTree` 清理 |
| [19_sys_service_query.cpp](examples/19_sys_service_query.cpp) | §5.4 | SCM 打开、服务状态与配置查询 |
| [20_sys_service_create_delete.cpp](examples/20_sys_service_create_delete.cpp) | §5.4 | 创建临时服务、查询、删除（需管理员权限） |
| [21_sys_module_main.cpp](examples/21_sys_module_main.cpp) | §5.5 | 主模块、`ModuleOpen`、`ModulePath`、原生 HMODULE |
| [22_sys_module_load.cpp](examples/22_sys_module_load.cpp) | §5.5 | `ModuleLoad` / `LoadEx`、`ModuleSymbol` 调用、错误路径 |
| [23_sys_token_query.cpp](examples/23_sys_token_query.cpp) | §5.7 | 进程令牌 SID、提权状态、权限 LUID/查询 |
| [24_sys_token_duplicate.cpp](examples/24_sys_token_duplicate.cpp) | §5.7 | 令牌复制、模拟登录、线程令牌、恢复 |
| [25_mem_virtual_alloc.cpp](examples/25_mem_virtual_alloc.cpp) | §5.6 | VirtualAlloc 分配、保护切换、查询、系统内存状态 |
| [26_mem_heap_alloc.cpp](examples/26_mem_heap_alloc.cpp) | §5.6 | 进程堆分配、清零、堆块保护限制、零大小错误 |
| [27_io_sync_file.cpp](examples/27_io_sync_file.cpp) | §9 | 同步文件输出/输入流、Write/Read/Flush |
| [28_io_async_flush.cpp](examples/28_io_async_flush.cpp) | §9 | 异步文件流、IoTask、`Stream::flush` 队列屏障 |
| [29_net_resolve.cpp](examples/29_net_resolve.cpp) | §10 | DNS 解析、Endpoint 家族/端口/主机显示、错误路径 |
| [30_net_tcp_loopback.cpp](examples/30_net_tcp_loopback.cpp) | §10 | TCP 回环建连、收发、Shutdown、RAII 关闭 |
| [31_gdi_shapes.cpp](examples/31_gdi_shapes.cpp) | §7 | 离屏内存 DC/BackBuffer、画笔/画刷/字体、形状与文本 |
| [32_com_shell_link_persist.cpp](examples/32_com_shell_link_persist.cpp) | §8 | ShellLink 设置、`IPersistFile` 保存/重载 |
| [33_core_string.cpp](examples/33_core_string.cpp) | §2.9 | `winpp::String` UTF-8、码点数、校验、查找/截取/转换/移动 |

---

## 1. 兼容层（`compat/`）

> 示例：[03_compat_shims.cpp](examples/03_compat_shims.cpp)

### 1.1 标准检测宏（`config.hpp`）

| 宏 | 展开/取值 | 作用 | 位置 |
| --- | --- | --- | --- |
| `WINPP_CPLUSPLUS` | `_MSVC_LANG` 或 `__cplusplus` | 实际语言标准版本号；MSVC 的 `__cplusplus` 默认不可信，故优先 `_MSVC_LANG` | `include/winpp/compat/config.hpp:12` |
| `WINPP_CXX_STD` | `11` / `17` / `23` | 归一化标准版本；低于 C++11 时报错 | `include/winpp/compat/config.hpp:18`–`:25`（各标准分支）· `:27`（`#error` 指令） |
| `WINPP_HAS_STRING_VIEW` | 布尔 | 是否有 `std::string_view`（C++17+） | `include/winpp/compat/config.hpp:31` |
| `WINPP_HAS_IF_CONSTEXPR` | 布尔 | 是否有 `if constexpr` | `include/winpp/compat/config.hpp:32` |
| `WINPP_HAS_STRUCTURED_BIND` | 布尔 | 是否支持结构化绑定 | `include/winpp/compat/config.hpp:33` |
| `WINPP_HAS_SPAN` | 布尔 | 是否有 `std::span`（C++20+） | `include/winpp/compat/config.hpp:34` |
| `WINPP_HAS_EXPECTED` | 布尔 | 是否有 `std::expected`（C++23） | `include/winpp/compat/config.hpp:35` |
| `WINPP_HAS_NODISCARD` | 布尔 | 是否支持 `[[nodiscard]]` | `include/winpp/compat/config.hpp:36` |

> 注意：`include/winpp/compat/config.hpp:27` 当前写的是 `#  error "..."`（第 27 行），不是标准预处理指令 `#error`——低于 C++11 时编译器会报「未知指令」而不是这条友好提示。这是重命名时误改的，属于源码待修问题。

### 1.2 分发形态宏（`export.hpp`）

| 宏 | 取值 | 作用 | 位置 |
| --- | --- | --- | --- |
| 自动判定 | 未定义任何形态宏时默认 header-only | 单文件直接编译（如 IDE 里只编译一个 `.cpp`）也能用，无需链接预编译库 | `include/winpp/compat/export.hpp:18`–`:21` |
| `WINPP_API` | 空 / `__declspec(dllexport)` / `__declspec(dllimport)` | 符号导出与导入：header-only 与静态库为空，DLL 构建侧导出、使用侧导入 | `include/winpp/compat/export.hpp:24`（header-only）· `:27`（构建 DLL）· `:30`（使用 DLL）· `:34`（静态库） |
| `WINPP_INLINE` | `inline` / 空 | 实现片段（`detail/*.inl`）的内联标记：header-only 下防多 TU 重定义，库模式下留空以产生唯一外部符号 | `include/winpp/compat/export.hpp:25`（header-only）· `:28` / `:31` / `:35`（库模式为空） |

### 1.3 只读视图垫片（`shims.hpp`）

C++17 及以上直接 `using std::string_view` 并 `typedef` 出 `StringView` / `WStringView`；以下成员只在 C++11/14（或 C++17 无 `span`）时由自研垫片提供，签名刻意与标准库对齐。

#### `BasicStringView<CharT>`

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `npos` | — | `static const size_type` | 「未找到」哨兵值，`(size_type)-1` | `include/winpp/compat/shims.hpp:54` |
| `BasicStringView()` | — | 空视图 | 默认构造，`data=nullptr, size=0` | `include/winpp/compat/shims.hpp:56` |
| `BasicStringView(const CharT* s)` | `s`：以 NUL 结尾的字符串 | — | 从 C 字符串构造，自动求长度；`s` 为空指针时长度为 0 | `include/winpp/compat/shims.hpp:57` |
| `BasicStringView(const CharT* s, size_type n)` | `s`：起始指针；`n`：长度 | — | 从指针+长度构造，不要求 NUL 结尾 | `include/winpp/compat/shims.hpp:59` |
| `BasicStringView(const std::basic_string<...>&)` | `s`：任意 `basic_string` | — | 从 `winpp::String` / `std::wstring` 隐式构造 | `include/winpp/compat/shims.hpp:61` |
| `data()` | — | `const CharT*` | 底层数据指针 | `include/winpp/compat/shims.hpp:65` |
| `size()` / `length()` | — | `size_type` | 字符数（非字节数） | `include/winpp/compat/shims.hpp:66`（`size`）· `:67`（`length`） |
| `empty()` | — | `bool` | 是否为空 | `include/winpp/compat/shims.hpp:68` |
| `begin()` / `end()` / `cbegin()` / `cend()` | — | `const_iterator` | 只读迭代器，支持范围 `for` | `include/winpp/compat/shims.hpp:70`–`:73` |
| `operator[](size_type i)` | `i`：下标 | `const CharT&` | 无越界检查的随机访问 | `include/winpp/compat/shims.hpp:75` |
| `front()` / `back()` | — | `const CharT&` | 首/尾字符，调用方保证非空 | `include/winpp/compat/shims.hpp:76`–`:77` |
| `remove_prefix(size_type n)` | `n`：要移除的前缀长度 | `void` | 前移 `data_` 并缩短 `size_`，不检查越界 | `include/winpp/compat/shims.hpp:79` |
| `remove_suffix(size_type n)` | `n`：要移除的后缀长度 | `void` | 缩短 `size_`，不检查越界 | `include/winpp/compat/shims.hpp:80` |
| `substr(pos, n = npos)` | `pos`：起始下标；`n`：最大长度 | `BasicStringView` | 取子视图；`pos` 越界时收缩到 `size()`，`n` 超过剩余长度时截断 | `include/winpp/compat/shims.hpp:82` |
| `compare(other)` | `other`：另一个视图 | `int` | 字典序比较：小于返回负、等于 0、大于返回正 | `include/winpp/compat/shims.hpp:89` |
| `find(CharT ch, pos = 0)` | `ch`：待查字符；`pos`：起始下标 | `size_type` | 线性查找首个匹配字符，找不到返回 `npos` | `include/winpp/compat/shims.hpp:98` |
| `to_string()` | — | `std::basic_string<CharT>` | 拷贝成拥有所有权的字符串；空视图返回空串 | `include/winpp/compat/shims.hpp:105` |
| `operator==` / `!=` | 两个视图 | `bool` | 长度相同且逐字符相等 | `include/winpp/compat/shims.hpp:110`（`==`）· `:115`（`!=`） |
| `operator<` / `>` / `<=` / `>=` | 两个视图 | `bool` | 基于 `compare` 的字典序关系 | `include/winpp/compat/shims.hpp:116`–`:119` |
| `StringView` / `WStringView` | — | 类型别名 | `BasicStringView<char>` / `<wchar_t>`；C++17+ 为 `std::string_view` / `std::wstring_view` 的 typedef | `include/winpp/compat/shims.hpp:42`–`:43`（C++17+）· `:129`–`:130`（垫片） |

#### `span<T>`

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `span()` | — | 空视图 | `data=nullptr, size=0` | `include/winpp/compat/shims.hpp:149` |
| `span(T* data, size_type n)` | `data`：起始指针；`n`：元素个数 | — | 从指针+长度构造 | `include/winpp/compat/shims.hpp:150` |
| `span(T (&arr)[N])` | `arr`：C 数组 | — | 从定长数组构造，长度推导为 `N` | `include/winpp/compat/shims.hpp:153` |
| `data()` | — | `T*` | 底层指针 | `include/winpp/compat/shims.hpp:155` |
| `size()` | — | `size_type` | 元素个数 | `include/winpp/compat/shims.hpp:156` |
| `size_bytes()` | — | `size_type` | 元素个数 × `sizeof(T)` | `include/winpp/compat/shims.hpp:157` |
| `empty()` | — | `bool` | 是否为空 | `include/winpp/compat/shims.hpp:158` |
| `begin()` / `end()` | — | `T*` | 迭代器，支持范围 `for` | `include/winpp/compat/shims.hpp:160`–`:161` |
| `operator[](size_type i)` | `i`：下标 | `T&` | 无越界检查的访问 | `include/winpp/compat/shims.hpp:163` |
| `WINPP_NODISCARD` | — | 属性宏 | C++17 下 `[[nodiscard]]`，GCC/Clang 旧标准下 `__attribute__((warn_unused_result))`，否则为空 | `include/winpp/compat/shims.hpp:28`（C++17）· `:30`（GCC/Clang）· `:32`（兜底） |

---

## 2. 核心类型（`core/`）

> 示例：[01_core_error_result.cpp](examples/01_core_error_result.cpp)（error / result / 宏）、[02_core_handle_string.cpp](examples/02_core_handle_string.cpp)（句柄 / traits / 字符串）

### 2.1 `winpp::error`

出错信息载体：Win32 错误码、可选 `std::error_code`、出错位置字符串。拷贝开销小，`message()` 才会真正格式化。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `unsigned long code` | — | 字段 | Win32 错误码；`0` 表示没有 Win32 来源 | `include/winpp/core/error.hpp` |
| `std::error_code Sys` | — | 字段 | 可选 `std::error_code` 来源（含自有 `WinPPErrorCategory`） | `include/winpp/core/error.hpp` |
| `String context` | — | 字段 | 出错位置，拥有自己的 UTF-8 内存；可传临时字符串 | `include/winpp/core/error.hpp` |
| `error()` | — | 空错误 | 默认构造：`code=0`、无 `Sys`，即「无错误」 | `include/winpp/core/error.hpp` |
| `error(unsigned long c, StringView ctx = {})` | `c`：Win32 错误码；`ctx`：出错位置 | — | 从 Win32 错误码构造（拷贝 context） | `include/winpp/core/error.hpp` |
| `error(std::error_code ec, StringView ctx = {})` | `ec`：标准/自有错误码；`ctx`：出错位置 | — | 从 `std::error_code` 构造（`explicit`） | `include/winpp/core/error.hpp` |
| `message()` | — | `winpp::String` | 延迟格式化为 UTF-8 消息：优先 `code`，其次 `Sys`，都没有返回空串；`system_category` 消息按 ACP 转 UTF-8 | `include/winpp/core/error.hpp` |
| `operator bool()` | — | `bool` | 是否有错误（`code != 0` 或 `Sys` 有效），`explicit`；`MakeError` 产生的错误恒为 true | `include/winpp/core/error.hpp` |

非 Win32 业务错误使用 `enum class WinPPErrorCode`（`noText` / `typeMismatch` / `lastErrorUnavailable` / `shellFailure`），通过 `MakeError(code, ctx)` 构造为 `code=0 + Sys` 的失败错误，不再用 `error(0u)` 产生「失败但布尔值为 false」的空错误。

### 2.2 错误相关自由函数

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `FormatWin32Message(unsigned long code)` | `code`：Win32 错误码 | `winpp::String` | 调用 `FormatMessageW` 取系统消息并转 UTF-8，去掉尾部 `\r`/`\n`；查不到时返回 `"未知错误（Win32 错误码 N）"` | `include/winpp/core/error.hpp` · `detail/error.inl` |
| `FormatStdError(const std::error_code& ec)` | `ec`：标准/自有错误码 | `winpp::String` | 统一转 UTF-8：自有类别/generic 直出，`system_category` 按 ACP 转 UTF-8 | `include/winpp/core/error.hpp` · `detail/error.inl` |
| `WinPPErrorCategory()` | — | `const std::error_category&` | 自有错误类别单例，`name()=="winpp"`，消息为 UTF-8 | `include/winpp/core/error.hpp` · `detail/error.inl` |
| `MakeError(WinPPErrorCode code, StringView context = {})` | `code`：自有错误码；`context`：出错位置 | `winpp::error` | 构造业务错误：`code=0`、`Sys` 为自有类别错误码，`operator bool()==true`；`noexcept` | `include/winpp/core/error.hpp` · `detail/error.inl` |
| `CaptureLastError(StringView context = {})` | `context`：出错位置标签 | `winpp::error` | 读取当前线程 `GetLastError()`；若为 0 则返回 `lastErrorUnavailable` 业务错误，不再产生空错误；`noexcept` | `include/winpp/core/error.hpp` · `detail/error.inl` |
| `IsNotFound(const error& e)` | `e`：错误对象 | `bool` | 判定是否为 `ERROR_FILE_NOT_FOUND`（2） | `include/winpp/core/error.hpp:50` |
| `IsAccessDenied(const error& e)` | `e`：错误对象 | `bool` | 判定是否为 `ERROR_ACCESS_DENIED`（5） | `include/winpp/core/error.hpp:51` |
| `IsAlreadyExists(const error& e)` | `e`：错误对象 | `bool` | 判定是否为 `ERROR_ALREADY_EXISTS`（183） | `include/winpp/core/error.hpp:52` |

### 2.3 `winpp::result<T>`

成功持值、失败持 `error` 的判别联合。三档标准统一自研实现（C++11 用匿名 union + 手动生命周期），**不抛异常**，失败时 `value()` 走 `std::terminate()`。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `result(const T& v)` | `v`：值 | — | 构造成功结果，拷贝 `v` | `include/winpp/core/result.hpp:25` |
| `result(T&& v)` | `v`：值 | — | 构造成功结果，移动 `v` | `include/winpp/core/result.hpp:26` |
| `result(winpp::error e)` | `e`：错误 | — | 构造失败结果（隐式转换，支持 `return winpp::CaptureLastError(...)`） | `include/winpp/core/result.hpp:27` |
| `result(const result& o)` | `o`：源结果 | — | 拷贝构造，按当前状态复制值或错误 | `include/winpp/core/result.hpp:29` |
| `result(result&& o)` | `o`：源结果 | — | 移动构造，`noexcept` | `include/winpp/core/result.hpp:34` |
| `operator=(const result& o)` | `o`：源结果 | `result&` | 拷贝赋值；状态不同则先析构再重建 | `include/winpp/core/result.hpp:39` |
| `operator=(result&& o)` | `o`：源结果 | `result&` | 移动赋值，`noexcept` | `include/winpp/core/result.hpp:54` |
| `~result()` | — | — | 按当前状态析构值或错误 | `include/winpp/core/result.hpp:69` |
| `HasValue()` | — | `bool` | 是否成功 | `include/winpp/core/result.hpp:71` |
| `operator bool()` | — | `bool` | 是否成功（`explicit`），支持 `if (r)` | `include/winpp/core/result.hpp:72` |
| `T& value()` / `const T& value() const&` / `T&& value() &&` | — | 值的引用（左值/常量左值/右值） | 成功时返回内部值；失败时 `std::terminate()` | `include/winpp/core/result.hpp:74`–`:76` |
| `error()` | — | `const winpp::error&` | 取错误；**仅在失败时有效** | `include/winpp/core/result.hpp:79` |
| `ValueOr(U&& fallback)` | `fallback`：失败时使用的兜底值 | `T` | 成功返回值，失败返回 `fallback`（转换为 `T`） | `include/winpp/core/result.hpp:82` |
| `map(F&& f)` | `f`：`T -> U` 的转换函数 | `result<std::decay<U>>` | 成功时把值交给 `f` 并包装成新结果；失败时原样传递错误（此名未随规范改名） | `include/winpp/core/result.hpp:88` |
| `AndThen(F&& f)` | `f`：`T -> result<U>` 的续接函数 | `result<U>`（`f` 的返回类型） | 成功时调用 `f`，失败时短路并转移错误 | `include/winpp/core/result.hpp:97` |

### 2.4 `winpp::result<void>`

没有值、只表达成败的特化。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `result()` | — | 成功结果 | 默认构造为成功 | `include/winpp/core/result.hpp:132` |
| `result(winpp::error e)` | `e`：错误 | — | 构造失败结果 | `include/winpp/core/result.hpp:133` |
| `HasValue()` | — | `bool` | 是否成功 | `include/winpp/core/result.hpp:135` |
| `operator bool()` | — | `bool` | 是否成功（`explicit`） | `include/winpp/core/result.hpp:136` |
| `value()` | — | `void` | 成功时无事发生；失败时 `std::terminate()` | `include/winpp/core/result.hpp:138` |
| `error()` | — | `const winpp::error&` | 取错误 | `include/winpp/core/result.hpp:140` |
| `AndThen(F&& f)` | `f`：`() -> result<U>` 的续接函数 | `result<U>` | 成功时调用 `f`，失败时短路并转移错误（`void` 版没有 `map`） | `include/winpp/core/result.hpp:144` |

### 2.5 结果工厂

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `Ok(T&& v)` | `v`：任意值 | `result<std::decay<T>::type>` | 构造成功结果，自动退化引用/数组类型 | `include/winpp/core/result.hpp:159` |
| `fail(winpp::error e)` | `e`：错误 | `result<void>` | 构造失败的 `result<void>` | `include/winpp/core/result.hpp:163` |

### 2.6 错误传播宏（`check.hpp`）

| 宏 | 参数 | 展开后的效果 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `WINPP_TRY(var, expr)` | `var`：承接值的变量名；`expr`：返回 `result<T>` 的表达式 | `auto tmp = expr; if (!tmp) return tmp.error(); auto var = std::move(tmp.value())` | 成功则把值移动进 `var`，失败则把错误直接 `return` 给调用者（依赖 `result<T>` 的隐式 error 构造） | `include/winpp/core/check.hpp:22` |
| `WINPP_TRY_VOID(expr)` | `expr`：返回 `result<void>` 的表达式 | `auto tmp = expr; if (!tmp) return tmp.error()` | 只做失败短路，不绑定值 | `include/winpp/core/check.hpp:29` |

### 2.7 `winpp::BasicHandle<Traits>`

通用 RAII 句柄模板，行为由 `Traits` 决定（无效值、关闭方式）。**只可移动、不可拷贝**，移动后源对象自动无效。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `BasicHandle()` | — | 无效句柄 | 默认构造，持有 `Traits::invalid()` | `include/winpp/core/handle.hpp:18` |
| `BasicHandle(value_type h)` | `h`：原始句柄 | — | 接管句柄所有权（`explicit`） | `include/winpp/core/handle.hpp:20` |
| `BasicHandle(BasicHandle&& other)` | `other`：源句柄对象 | — | 移动构造，源对象经 `release()` 置空 | `include/winpp/core/handle.hpp:22` |
| `operator=(BasicHandle&& other)` | `other`：源句柄对象 | `BasicHandle&` | 移动赋值，先 `reset(other.release())` | `include/winpp/core/handle.hpp:24` |
| `BasicHandle(const BasicHandle&)` / `operator=(const BasicHandle&)` | — | — | 拷贝构造/赋值被 `delete` | `include/winpp/core/handle.hpp:29`–`:30` |
| `~BasicHandle()` | — | — | 析构时 `reset()`，按 traits 释放 | `include/winpp/core/handle.hpp:32` |
| `IsValid()` | — | `bool` | 句柄是否有效（不等于 `Traits::invalid()`） | `include/winpp/core/handle.hpp:34` |
| `get()` | — | `value_type` | 逃生通道：取回原始句柄，不转移所有权 | `include/winpp/core/handle.hpp:37` |
| `release()` | — | `value_type` | 放弃所有权并返回原始句柄，自身置为无效 | `include/winpp/core/handle.hpp:40` |
| `reset(value_type h = Traits::invalid())` | `h`：新句柄（默认无效） | `void` | 释放旧句柄并接管新句柄，`noexcept` | `include/winpp/core/handle.hpp:46` |
| `operator bool()` | — | `bool` | 等价于 `IsValid()`（`explicit`） | `include/winpp/core/handle.hpp:51` |

### 2.8 句柄 traits（`traits.hpp`）

每个 traits 提供 `value_type`、`invalid()`（无效值）与 `close(h)`（释放方式）。

| traits | `value_type` | `invalid()` | `close(h)` 行为 | 位置 |
| --- | --- | --- | --- | --- |
| `FileTraits` | `HANDLE` | `INVALID_HANDLE_VALUE` | 非空且非 `INVALID_HANDLE_VALUE` 时 `CloseHandle` | `include/winpp/core/traits.hpp:20` |
| `EventTraits` | `HANDLE` | `nullptr` | 非空时 `CloseHandle` | `include/winpp/core/traits.hpp:29` |
| `MutexTraits` | `HANDLE` | `nullptr` | 非空时 `CloseHandle` | `include/winpp/core/traits.hpp:35` |
| `SemaphoreTraits` | `HANDLE` | `nullptr` | 非空时 `CloseHandle` | `include/winpp/core/traits.hpp:41` |
| `ModuleTraits` | `HMODULE` | `nullptr` | 非空时 `FreeLibrary` | `include/winpp/core/traits.hpp:48` |
| `RegistryTraits` | `HKEY` | `nullptr` | 非空时 `RegCloseKey` | `include/winpp/core/traits.hpp:55` |
| `PenTraits` | `HPEN` | `nullptr` | 非空时 `DeleteObject` | `include/winpp/core/traits.hpp:62` |
| `BrushTraits` | `HBRUSH` | `nullptr` | 非空时 `DeleteObject` | `include/winpp/core/traits.hpp:68` |
| `FontTraits` | `HFONT` | `nullptr` | 非空时 `DeleteObject` | `include/winpp/core/traits.hpp:74` |
| `BitmapTraits` | `HBITMAP` | `nullptr` | 非空时 `DeleteObject` | `include/winpp/core/traits.hpp:80` |

别名（`BasicHandle<Traits>` 的实例化）：

| 别名 | 定义 | 位置 |
| --- | --- | --- |
| `FileHandle` | `BasicHandle<FileTraits>` | `include/winpp/core/traits.hpp:86` |
| `EventHandle` | `BasicHandle<EventTraits>` | `include/winpp/core/traits.hpp:87` |
| `MutexHandle` | `BasicHandle<MutexTraits>` | `include/winpp/core/traits.hpp:88` |
| `SemaphoreHandle` | `BasicHandle<SemaphoreTraits>` | `include/winpp/core/traits.hpp:89` |
| `ModuleHandle` | `BasicHandle<ModuleTraits>` | `include/winpp/core/traits.hpp:90` |
| `RegistryKey` | `BasicHandle<RegistryTraits>` | `include/winpp/core/traits.hpp:91` |
| `PenHandle` | `BasicHandle<PenTraits>` | `include/winpp/core/traits.hpp:92` |
| `BrushHandle` | `BasicHandle<BrushTraits>` | `include/winpp/core/traits.hpp:93` |
| `FontHandle` | `BasicHandle<FontTraits>` | `include/winpp/core/traits.hpp:94` |
| `BitmapHandle` | `BasicHandle<BitmapTraits>` | `include/winpp/core/traits.hpp:95` |

### 2.9 字符串与转换（`string.hpp`）

#### `winpp::String`（别名 `winpp::string`）

UTF-8 高性能字符串类，公共 API 的文本返回值统一使用它（入参仍用 `StringView`）：

- **内部存储**：始终以 UTF-8 字节连续存储，`c_str()` 保证以 `'\0'` 结尾；`size()`/`length()` 返回字节数，`CodePointCount()` 返回 Unicode 码点数，`IsValidUtf8()` 做严格 UTF-8 合法性检查。
- **SSO + 移动语义**：内联 15 字节短字符串免堆分配；移动构造/赋值 O(1) 窃取堆缓冲；`append` 用 `memmove` 安全处理自追加（如 `s += s`）。
- **常用操作**：构造自 `const char*` / `StringView` / `std::string`、拷贝/移动、`append` / `operator+=` / `push_back`、`reserve` / `shrink_to_fit` / `resize` / `clear`、`substr` / `find` / `compare`、`to_string()` 转回 `std::string`。
- **互操作**：隐式转换为 `StringView`（可直接传给所有 `StringView` 入参），支持与 `String` / `StringView` / `const char*` / `std::string` 的 `==` / `!=` 比较。
- **注意**：构造/赋值不校验 UTF-8（避免热路径开销），需要校验时调用 `IsValidUtf8()`；`std::string` 构造为 `explicit`，避免与 `StringView` 隐式转换产生歧义。

```cpp
winpp::String s = "你好";
s += "，WinAPI++";
s.CodePointCount();                 // Unicode 码点数
winpp::StringView v = s;            // 隐式转为视图
winpp::String part = s.substr(0, 6); // 按字节截取：前两个汉字
std::string std_s = s.to_string();   // 需要 std::string 时显式转换
```

#### 转换函数与 WideString

| 函数/成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `ToUtf8(WStringView w)` | `w`：UTF-16 宽字符串视图 | `winpp::String` | 用 `WideCharToMultiByte(CP_UTF8)` 转 UTF-8；空输入或转换失败返回空串 | 声明 `include/winpp/core/string.hpp` · 实现 `include/winpp/detail/string.inl` |
| `ToWide(StringView u8)` | `u8`：UTF-8 字符串视图 | `std::wstring` | 用 `MultiByteToWideChar(CP_UTF8)` 转 UTF-16；空输入或转换失败返回空串 | 声明 `include/winpp/core/string.hpp:16` · 实现 `include/winpp/detail/string.inl:34` |
| `WideString(StringView u8)` | `u8`：UTF-8 文本 | — | 轻量适配器构造，内部完成一次 UTF-8 → UTF-16 转换并持有结果 | `include/winpp/core/string.hpp:22` |
| `c_str()` | — | `const wchar_t*` | 取转换结果的 NUL 结尾指针，生命周期跟随 `WideString` 对象 | `include/winpp/core/string.hpp:24` |
| `operator const wchar_t*()` | — | `const wchar_t*` | 隐式转换，调用 Win32 `*W` API 时无需 `.c_str()` | `include/winpp/core/string.hpp:25` |
| `str()` | — | `const std::wstring&` | 取内部 `std::wstring`，可读长度 | `include/winpp/core/string.hpp:27` |

---

### 2.10 统一 Handle 机制（`core/handle.hpp`）

- `enum class HandleKind : unsigned int`：`invalid`、`file`、`process`、`thread`、`registry`、`window`、`button`、`edit`、`list_box`、`tray_icon`、`device_context`、`pen`、`brush`、`font`、`back_buffer`、`module`、`service`、`service_manager`、`console`、`memory`、`socket`、`token`，并预留 `event`、`mutex`、`semaphore`。
- `struct handle`（别名 `using Handle = handle`）：公开字段 `unsigned long long HandleID`（0 表示无效）与 `HandleKind kind`（浅层类型信息）；**不提供业务成员函数**。拷贝/移动/析构用于引用计数型 RAII：拷贝共享同一 HandleID，最后一个副本析构时释放资源并把槽位回收到复用池。
- `WINPP_NODISCARD bool IsValid(const handle& h) noexcept`：句柄有效、表项存活且 `kind` 与表项一致。
- `void close(handle& h) noexcept`：释放当前引用并把 h 置为无效；其他副本仍然有效。
- 内部句柄表：所有 `InternalXXHandle` 放在同一张表中；`HandleID` 高 32 位为 generation、低 32 位为槽位下标+1。槽位按 `HandleKind` 进入各自的复用池，复用会递增 generation，因此所有存活 Handle 的 ID 唯一，过期 Handle 不会误指向新资源。
- 类型核对：查表时同时核对 `Handle.kind` 与表项真实 `kind`，再转换为对应的 `InternalFileHandle` / `InternalProcessHandle` / `InternalRegistryHandle` / `InternalWindowHandle` / `InternalButtonHandle` / `InternalEditHandle` / `InternalListBoxHandle` / `InternalTrayIconHandle` / `InternalDcHandle` / `InternalPenHandle` / `InternalBrushHandle` / `InternalFontHandle` / `InternalBackBufferHandle` / `InternalServiceHandle` / `InternalServiceManagerHandle` / `InternalConsoleHandle` / `InternalModuleHandle` / `InternalMemoryHandle` / `InternalSocketHandle` / `InternalTokenHandle`。无效或错类型返回错误码 `6`（`ERROR_INVALID_HANDLE` 语义）。

## 3. 文件系统（`winpp::fs`）

### 3.1 `access`

`enum class access { read, write, read_write };`（语义不变）。

### 3.2 `winpp::fs::file`（内部实现）

`class file` 保留为底层 RAII 实现类；对外不直接返回它。

### 3.3 `fs::open`

```cpp
WINPP_NODISCARD WINPP_API result<handle> open(StringView path, access acc);
```

打开文件并返回 `HandleKind::file` 的句柄；write 模式截断/创建，read_write 模式保留已有内容。失败返回 Win32 错误。

### 3.4 路径工具（`path.hpp`）

`join`、`GetFullPath`、`exists`、`remove`、`GetKnownFolder` 保持不变。

### 3.5 文件句柄操作（自由函数）

| 函数 | 返回 | 说明 |
| --- | --- | --- |
| `ReadText(const handle& h)` | `result<winpp::String>` | 读整个文件为 UTF-8 文本（自动识别 BOM） |
| `ReadAll(const handle& h)` | `result<std::vector<unsigned char>>` | 读整个文件为原始字节 |
| `write(const handle& h, StringView data)` | `result<void>` | 写入 UTF-8 文本 |
| `GetSize(const handle& h)` | `result<unsigned long long>` | 文件大小 |
| `GetNative(const handle& h)` | `result<HANDLE>` | 取原始 HANDLE（逃生通道） |

以上函数均核对 `HandleKind::file`；无效/错类型返回 `error(6, "fs::...")`。

---

## 4. 进程（`winpp::sys`）

### 4.1 `ProcessOptions`

字段：`command_line`、`working_dir`、`capture_stdout`、`capture_stderr`、`timeout_ms`（0 表示不超时；超时终止子进程并返回 `error(1460, "sys::run timeout")`，即 `ERROR_TIMEOUT`）。

### 4.2 `ProcessResult`

字段：`exit_code`、`out`、`err`。

### 4.3 `sys::run`

```cpp
WINPP_NODISCARD WINPP_API result<ProcessResult> run(const ProcessOptions& opts);
```

同步执行并返回退出码/捕获输出（值对象，不属于句柄表）。

- `command_line` 为空直接返回 `error(87, "CreateProcessW")`（`ERROR_INVALID_PARAMETER`）。
- 仅捕获 stdout 时，stderr 接回父进程的 `STD_ERROR_HANDLE`，不会混入 stdout；仅捕获 stderr 时同理。
- 管道创建、`SetHandleInformation`、`CreateProcessW` 失败路径均回收已创建的句柄；不使用捕获时 `bInheritHandles=FALSE`，捕获时仅继承所需管道写端（仍未使用 `PROC_THREAD_ATTRIBUTE_HANDLE_LIST` 白名单，见已知限制）。

### 4.4 `sys::process::spawn`

```cpp
WINPP_NODISCARD static result<handle> spawn(const ProcessOptions& opts);
```

异步启动，返回 `HandleKind::process` 的句柄。

### 4.5 进程 Handle 操作（自由函数）

| 函数 | 返回 | 说明 |
| --- | --- | --- |
| `wait(const handle& p)` | `result<unsigned long>` | 等待退出并取退出码 |
| `kill(const handle& p, unsigned long exit_code = 1)` | `result<void>` | 终止进程 |
| `GetCapturedStdout(const handle& p)` | `result<winpp::String>` | spawn 时捕获的 stdout |
| `GetCapturedStderr(const handle& p)` | `result<winpp::String>` | spawn 时捕获的 stderr |
| `GetNative(const handle& p)` | `result<HANDLE>` | 取进程原生 HANDLE |

以上函数均核对 `HandleKind::process`。

---

## 5. 系统工具（`winpp::sys`）

> 示例：[06_sys_registry.cpp](examples/06_sys_registry.cpp)（注册表）、[07_sys_env_time.cpp](examples/07_sys_env_time.cpp)（环境变量与时间）

### 5.1 注册表 `sys::key`

`class key` 保留为内部实现类；创建/打开直接返回统一句柄：

```cpp
WINPP_NODISCARD static result<handle> key::open(HKEY root, StringView subkey,
                                                unsigned long access = KEY_READ);
WINPP_NODISCARD static result<handle> key::create(HKEY root, StringView subkey,
                                                  unsigned long access = KEY_WRITE);
```

均返回 `HandleKind::registry` 的句柄。

注册表句柄操作（自由函数，核对 `HandleKind::registry`）：

| 函数 | 返回 |
| --- | --- |
| `GetString(const handle& h, StringView name)` | `result<winpp::String>` |
| `GetDword(const handle& h, StringView name)` | `result<unsigned long>` |
| `SetString(const handle& h, StringView name, StringView value)` | `result<void>` |
| `SetDword(const handle& h, StringView name, unsigned long value)` | `result<void>` |
| `RemoveValue(const handle& h, StringView name)` | `result<void>` |
| `RemoveSubkey(const handle& h, StringView subkey)` | `result<void>` |
| `RemoveTree(const handle& h, StringView subkey)` | `result<void>` |
| `GetKeyNative(const handle& h)` | `result<HKEY>` |

### 5.2 环境变量（`env.hpp`）

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `GetEnv(StringView name)` | `name`：变量名 | `result<winpp::String>` | 读取环境变量为 UTF-8；不存在时返回 `error(203, "GetEnvironmentVariableW")`（`ERROR_ENVVAR_NOT_FOUND`），其他失败用 `CaptureLastError` | 声明 `include/winpp/sys/env.hpp:15` · 实现 `include/winpp/detail/env.inl:18` |
| `SetEnv(StringView name, StringView value)` | `name`：变量名；`value`：变量值 | `result<void>` | 设置当前进程环境变量（`SetEnvironmentVariableW`） | 声明 `include/winpp/sys/env.hpp:16` · 实现 `include/winpp/detail/env.inl:36` |
| `UnsetEnv(StringView name)` | `name`：变量名 | `result<void>` | 删除环境变量（传 `nullptr` 给 `SetEnvironmentVariableW`） | 声明 `include/winpp/sys/env.hpp:17` · 实现 `include/winpp/detail/env.inl:45` |
| `ExpandEnv(StringView input)` | `input`：含 `%VAR%` 的文本 | `winpp::String` | 用 `ExpandEnvironmentStringsW` 展开 `%VAR%` 引用并转 UTF-8；失败时原样返回输入 | 声明 `include/winpp/sys/env.hpp:20` · 实现 `include/winpp/detail/env.inl:53` |

### 5.3 时间（`time.hpp`）

#### `sys::SystemTime`

| 字段 | 类型 | 含义 | 位置 |
| --- | --- | --- | --- |
| `year` | `unsigned short` | 年（如 2026） | `include/winpp/sys/time.hpp:14` |
| `month` | `unsigned short` | 月（1–12） | `include/winpp/sys/time.hpp:15` |
| `day` | `unsigned short` | 日（1–31） | `include/winpp/sys/time.hpp:16` |
| `hour` | `unsigned short` | 时（0–23） | `include/winpp/sys/time.hpp:17` |
| `minute` | `unsigned short` | 分（0–59） | `include/winpp/sys/time.hpp:18` |
| `second` | `unsigned short` | 秒（0–59） | `include/winpp/sys/time.hpp:19` |
| `millisecond` | `unsigned short` | 毫秒（0–999） | `include/winpp/sys/time.hpp:20` |

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `NowLocal()` | — | `SystemTime` | 取本地时间（`GetLocalTime`） | 声明 `include/winpp/sys/time.hpp:23` · 实现 `include/winpp/detail/time.inl:34` |
| `NowUtc()` | — | `SystemTime` | 取 UTC 时间（`GetSystemTime`） | 声明 `include/winpp/sys/time.hpp:24` · 实现 `include/winpp/detail/time.inl:40` |
| `NowUnixMillis()` | — | `unsigned long long` | 当前时间距 1970-01-01 的毫秒数：`GetSystemTimeAsFileTime` 的 100ns 计数除以 10000，再减去 1601→1970 的偏移；早于 1970 时返回 0 | 声明 `include/winpp/sys/time.hpp:27` · 实现 `include/winpp/detail/time.inl:46` |
| `FormatTime(const SystemTime& t)` | `t`：时间结构 | `winpp::String` | 格式化为 `"YYYY-MM-DD HH:MM:SS"`（不含毫秒） | 声明 `include/winpp/sys/time.hpp:30` · 实现 `include/winpp/detail/time.inl:61` |

---

### 5.4 Windows 服务（`service.hpp`）

服务控制管理器与服务句柄分别使用 `HandleKind::service_manager` 和 `HandleKind::service`：

| 函数 | 返回 | 说明 |
| --- | --- | --- |
| `OpenServiceManager(unsigned long access = SC_MANAGER_CONNECT)` | `result<handle>` | 打开 SCM，返回 `service_manager` 句柄 |
| `ServiceOpen(const handle& manager, StringView name, unsigned long access = SERVICE_QUERY_STATUS)` | `result<handle>` | 打开服务，返回 `service` 句柄 |
| `ServiceCreate(const handle& manager, const ServiceCreateOptions& options)` | `result<handle>` | 创建服务，返回 `service` 句柄 |
| `ServiceDelete(const handle& service)` | `result<void>` | 标记删除服务 |
| `ServiceStart(const handle& service)` | `result<void>` | 启动服务 |
| `ServiceControl(const handle& service, unsigned long control)` / `ServiceControl(const handle&, ServiceControlCode)` | `result<ServiceStatus>` | 发送控制码并返回状态 |
| `ServiceStop(const handle&)` / `ServicePause(const handle&)` / `ServiceContinue(const handle&)` | `result<ServiceStatus>` | 常用控制封装 |
| `ServiceQueryStatus(const handle& service)` | `result<ServiceStatus>` | 查询 `SERVICE_STATUS_PROCESS`（含 PID、状态、checkpoint） |
| `ServiceQueryConfig(const handle& service)` | `result<ServiceConfig>` | 查询二进制路径、启动类型、账户、显示名等 |
| `ServiceChangeConfig(const handle& service, const ServiceChangeOptions& options)` | `result<void>` | 修改服务配置（未设置的字段用 `SERVICE_NO_CHANGE` 或空 StringView） |
| `ServiceGetNative(const handle& h)` | `result<SC_HANDLE>` | 取原生 SC_HANDLE（`service` / `service_manager` 均可） |

数据结构与枚举：

- `ServiceState`：`stopped`、`start_pending`、`stop_pending`、`running`、`continue_pending`、`pause_pending`、`paused`。
- `ServiceStartType`：`boot`、`system`、`auto_start`、`demand`、`disabled`。
- `ServiceErrorControl`：`ignore`、`normal`、`severe`、`critical`。
- `ServiceControlCode`：`stop`、`pause`、`continue_service`、`interrogate`、`shutdown`、`param_change`、`netbind_add`、`netbind_remove`、`netbind_enable`、`netbind_disable`。
- `ServiceStatus`：`state`、`service_type`、`controls_accepted`、`win32_exit_code`、`service_specific_exit_code`、`checkpoint`、`wait_hint`、`process_id`。
- `ServiceCreateOptions`：`service_name`、`display_name`、`binary_path`、`account`、`password`、`desired_access`、`service_type`、`start_type`、`error_control`。
- `ServiceChangeOptions`：`service_type`、`start_type`、`error_control`、`binary_path`、`load_order_group`、`account`、`password`、`display_name`（默认 `SERVICE_NO_CHANGE` 或空表示不改）。
- `ServiceConfig`：`service_type`、`start_type`、`error_control`、`binary_path`、`load_order_group`、`dependencies`、`account`、`display_name`。

所有服务函数都会核对 `Handle.kind` 与表项类型；用错 kind（例如把 `service_manager` 句柄传给 `ServiceQueryStatus`）返回错误码 6。服务操作通常需要管理员权限；创建/启动/删除服务应使用带相应 `SC_MANAGER_*`/`SERVICE_*` 权限的访问值。

---

### 5.5 DLL / 模块加载（`sys/module.hpp`）

模块句柄使用 `HandleKind::module`；`InternalModuleHandle` 保存 `HMODULE` 与所有权标志：加载得到的句柄在最后一个副本释放时调用 `FreeLibrary`；“打开/主模块”句柄不拥有模块，不调用 `FreeLibrary`。

| 函数 | 返回 | 说明 |
| --- | --- | --- |
| `ModuleLoad(StringView path)` | `result<handle>` | `LoadLibraryW`；空路径返回 87；失败返回 Win32 错误；拥有句柄 |
| `ModuleLoadEx(StringView path, unsigned long flags = 0)` | `result<handle>` | `LoadLibraryExW`；拥有句柄 |
| `ModuleOpen(StringView name)` | `result<handle>` | `GetModuleHandleW`；非拥有句柄（不 FreeLibrary）；空名返回 87 |
| `ModuleMain()` | `result<handle>` | 当前进程主模块（`GetModuleHandleW(nullptr)`）；非拥有句柄 |
| `ModuleSymbol(const handle& module, StringView name)` | `result<FARPROC>` | `GetProcAddress`；空名返回 87；未找到返回 Win32/自定义错误 |
| `ModulePath(const handle& module)` | `result<String>` | `GetModuleFileNameW` → UTF-8 完整路径（缓冲不足自动扩容，上限 32768） |
| `ModuleGetNative(const handle& module)` | `result<HMODULE>` | 原生模块句柄（逃生通道） |

无效或错 kind 的 handle 操作返回错误码 6；`ModuleLoad` 之后 `winpp::close(h)` 或最后一个副本析构即释放模块引用。

### 5.6 内存管理（`mem/memory.hpp`）

内存分配句柄使用 `HandleKind::memory`；`InternalMemoryHandle` 记录基址、请求大小和后端类型（虚拟内存区域 / 进程堆块），析构/最后副本释放时自动 `VirtualFree(MEM_RELEASE)` 或 `HeapFree(GetProcessHeap(), ...)`。

| 函数 | 返回 | 说明 |
| --- | --- | --- |
| `mem::alloc(std::size_t size, Protection protection = Protection::read_write)` | `result<handle>` | `VirtualAlloc(nullptr, size, MEM_COMMIT|MEM_RESERVE, protect)`；size 为 0 返回 87；返回零初始化虚拟内存 |
| `mem::AllocHeap(std::size_t size, unsigned long flags = 0)` | `result<handle>` | 进程默认堆 `HeapAlloc`；可传 `HEAP_ZERO_MEMORY`；size 为 0 返回 87 |
| `mem::GetPointer(const handle& h)` | `result<void*>` | 基地址 |
| `mem::GetSize(const handle& h)` | `result<std::size_t>` | 请求大小 |
| `mem::protect(const handle& h, Protection p)` / `(..., unsigned long p)` | `result<unsigned long>` | 仅虚拟内存：`VirtualProtect`，返回旧保护值；堆块返回 87 |
| `mem::query(const handle& h)` | `result<MemoryInfo>` | `VirtualQuery`：`base_address` / `allocation_base` / `allocation_protect` / `region_size` / `state` / `protect` / `type` |
| `mem::lock(const handle& h)` / `mem::unlock(const handle& h)` | `result<void>` | 仅虚拟内存：`VirtualLock` / `VirtualUnlock`；堆块返回 87 |
| `mem::GetStatus()` | `result<MemoryStatus>` | `GlobalMemoryStatusEx`：`memory_load`、`total_physical`、`available_physical`、`total_page_file`、`available_page_file`、`total_virtual`、`available_virtual`、`available_extended_virtual` |
| `mem::PageSize()` / `mem::AllocationGranularity()` | `unsigned long` | `GetSystemInfo` 的页大小 / 分配粒度 |

`Protection`：`no_access`、`read_only`、`read_write`、`write_copy`、`execute`、`execute_read`、`execute_read_write`、`execute_write_copy`。分配得到的内存通过 `GetPointer` 读写，释放由 `winpp::close(h)` / 析构自动完成；无效或错 kind handle 操作返回错误码 6。

---

### 5.7 安全令牌（`sys/token.hpp`）

令牌句柄使用 `HandleKind::token` + `InternalTokenHandle`（拥有 `HANDLE`，最后释放时 `CloseHandle`）。

| 函数 | 返回 | 说明 |
| --- | --- | --- |
| `TokenOpenProcess(unsigned long access = TOKEN_QUERY)` | `result<handle>` | 打开当前进程令牌（`OpenProcessToken(GetCurrentProcess())`） |
| `TokenOpenProcess(const handle& process, unsigned long access = TOKEN_QUERY)` | `result<handle>` | 打开 `HandleKind::process` 进程的令牌 |
| `TokenOpenThread(unsigned long access = TOKEN_QUERY, bool openAsSelf = false)` | `result<handle>` | 打开当前线程模拟令牌；无线程令牌返回 `ERROR_NO_TOKEN` 1008 |
| `TokenDuplicate(const handle& token, unsigned long desiredAccess = TOKEN_ALL_ACCESS, TokenType type = impersonation, ImpersonationLevel level = impersonation)` | `result<handle>` | `DuplicateTokenEx`；`TokenType`：primary/impersonation；`ImpersonationLevel`：anonymous/identification/impersonation/delegation |
| `TokenQuery(const handle& token, int infoClass)` | `result<std::vector<unsigned char>>` | `GetTokenInformation` 两段缓冲；兼容首段 `ERROR_INSUFFICIENT_BUFFER` / `ERROR_BAD_LENGTH` |
| `TokenElevated(const handle& token)` | `result<bool>` | `TokenElevation` |
| `TokenUserSid(const handle& token)` | `result<String>` | `TokenUser` → `ConvertSidToStringSidW` → UTF-8 SID 字符串 |
| `TokenPrivilegeValue(StringView name)` | `result<LUID>` | `LookupPrivilegeValueW`；空名返回 87 |
| `TokenSetPrivilege(const handle& token, StringView name, bool enable = true)` | `result<void>` | `AdjustTokenPrivileges`；`ERROR_NOT_ALL_ASSIGNED` 返回错误码 1300 |
| `TokenHasPrivilege(const handle& token, StringView name)` | `result<bool>` | 查询 `TokenPrivileges` 中该 LUID 当前是否带 `SE_PRIVILEGE_ENABLED` |
| `TokenImpersonate(const handle& token)` | `result<void>` | `ImpersonateLoggedOnUser` |
| `TokenRevertToSelf()` | `result<void>` | `RevertToSelf` |
| `TokenGetNative(const handle& token)` | `result<HANDLE>` | 原生 HANDLE（不得自行 `CloseHandle`） |

- 无效/错 kind handle 返回错误码 6；`TokenSetPrivilege`/`TokenHasPrivilege` 空权限名经 `TokenPrivilegeValue` 返回 87。
- 当前未封装 SID/组枚举类型化结构、`CreateRestrictedToken`、`LogonUser`/`CreateProcessAsUser`、安全描述符/ACL。
- 受限令牌环境中系统可能允许禁用权限但不再允许启用（即使原始 `AdjustTokenPrivileges` 返回成功且属性不变）；测试仅验证禁用生效与调用成功。

---

## 6. 界面（`winpp::ui`）

> 界面层实现全部内联，三形态行为一致。消息处理器类型为
> `typedef std::function<LRESULT(winpp::handle, UINT, WPARAM, LPARAM)> handler;`。

### 6.1 `WindowOptions`

字段：`title`、`width`（默认 800）、`height`（默认 600）、`style`、`center`。

### 6.2 `window`

- `WINPP_NODISCARD static result<handle> window::create(const WindowOptions& opts);`  
  返回 `HandleKind::window` 的句柄；窗口回调收到该句柄。
- 具体操作改用命名空间函数（见 §6.9）。

### 6.3 `MessageLoop`

```cpp
int MessageLoop();
```

全局消息循环，收到 WM_QUIT 后返回 `msg.wParam`。

### 6.4 控件

- `WINPP_NODISCARD static result<handle> button::create(const handle& parent, StringView text, int id, int x, int y, int w, int h);`（`HandleKind::button`）
- `WINPP_NODISCARD static result<handle> edit::create(const handle& parent, StringView text, int id, int x, int y, int w, int h);`（`HandleKind::edit`）
- `WINPP_NODISCARD static result<handle> ListBox::create(const handle& parent, int id, int x, int y, int w, int h);`（`HandleKind::list_box`）

`parent` 必须是 `HandleKind::window` 的窗口句柄。

### 6.5 `ShowMessageBox`

```cpp
inline int ShowMessageBox(HWND owner, StringView text, StringView caption,
                          unsigned int type = MB_OK | MB_ICONINFORMATION);
```

### 6.6 DPI

- `void EnableDpiAwareness();`
- `unsigned int GetWindowDpi(HWND hwnd);`
- `WINPP_NODISCARD result<unsigned int> GetWindowDpi(const handle& w);`（窗口 Handle 重载）

### 6.7 `TrayIcon`

- `WINPP_NODISCARD static result<handle> TrayIcon::create(const handle& owner, unsigned int id, StringView tooltip, HICON icon = nullptr);`  
  返回 `HandleKind::tray_icon` 的句柄（owner 为窗口 Handle）。
- `result<void> RemoveTrayIcon(const handle& h);`
- `result<void> SetTrayTooltip(const handle& h, StringView tooltip);`
- `bool IsTrayIconAdded(const handle& h) noexcept;`

### 6.8 剪贴板（`clipboard.hpp`）

`GetClipboardText()` 与 `SetClipboardText(StringView)` 保持不变。

### 6.9 界面 Handle 操作（`ui/ops.hpp`）

| 函数 | 说明 |
| --- | --- |
| `result<void> show(const handle& h, int cmd = SW_SHOW)` | 窗口或控件显示 |
| `result<void> hide(const handle& h)` | 窗口或控件隐藏 |
| `result<void> close(const handle& h)` | 窗口投递 WM_CLOSE |
| `result<void> SetTitle(const handle& h, StringView title)` | 设置窗口标题 |
| `result<void> on(const handle& h, UINT msg, handler fn)` | 注册消息处理器 |
| `result<void> off(const handle& h, UINT msg)` | 注销消息处理器 |
| `result<int> run(const handle& h)` | 窗口局部消息循环 |
| `result<HWND> GetNative(const handle& h)` | 取窗口/控件 HWND |
| `result<void> SetText(const handle& h, StringView text)` | 控件文本 |
| `result<winpp::String> GetText(const handle& h)` | 控件文本 |
| `result<void> SetEnabled(const handle& h, bool on)` | 启用/禁用控件 |
| `result<void> AddItem(const handle& h, StringView text)` | ListBox 加项 |
| `result<int> GetCount(const handle& h)` | ListBox 项数 |
| `result<winpp::String> GetItem(const handle& h, int index)` | ListBox 取项 |
| `result<int> GetSelection(const handle& h)` | ListBox 当前选中 |
| `result<void> SetSelection(const handle& h, int index)` | ListBox 设置选中 |

所有函数按 Handle.kind 分派并核对内部表项类型；无效/错类型返回 `error(6, ...)`。

- **存活探测**：`InternalHandleBase::IsAlive()` 虚拟探测；窗口/控件类在系统销毁 HWND 后（如父窗口销毁导致子控件消失）`winpp::IsValid(handle)` 返回 false，后续 `ui::GetText`/`ui::GetNative` 等返回错误码 6，不会把已销毁 HWND 当有效资源。
- **回调重入安全**：`on`/`off` 由互斥锁保护；`dispatch` 只在锁内拷贝 `std::function`，解锁后执行，因此回调内再次 `on`/`off` 安全。`window` 的移动构造/赋值不同步迁移互斥锁，应在没有并发回调时移动。

---

## 7. GDI 绘制（`winpp::gdi`）

### 7.1 `DeviceContext`

内部实现类，创建统一返回 `HandleKind::device_context` 的句柄：

```cpp
WINPP_NODISCARD static result<handle> borrow(HDC h);
WINPP_NODISCARD static result<handle> FromWindow(HWND hwnd);
WINPP_NODISCARD static result<handle> CreateCompatible(HDC src);
```

`borrow` 借用外部 DC（析构不释放）；`FromWindow(nullptr)` 取屏幕 DC；`CreateCompatible` 建内存 DC。具体绘制改用自由函数（§7.4）。

### 7.2 `BackBuffer`（双缓冲）

```cpp
WINPP_NODISCARD static result<handle> BackBuffer::create(HDC target, int width, int height);
WINPP_NODISCARD static result<handle> BackBuffer::create(const handle& targetDc, int width, int height);
```

返回 `HandleKind::back_buffer` 的句柄；`flush` 改用自由函数 `gdi::flush(handle, int x = 0, int y = 0)`。
Handle 重载会把目标 DC 的 `handle` 保存在 `BackBuffer` 内保活（直到 BackBuffer 释放）；raw `HDC` 重载无法延长调用方 DC 生命周期。`SelectObject`/`BitBlt` 等失败会返回带错误码的 `result`。

### 7.3 GDI 对象与工厂（`objects.hpp`）

| 函数 | 返回 | 说明 |
| --- | --- | --- |
| `MakePen(COLORREF color, int width = 1, int style = PS_SOLID)` | `result<handle>` | `HandleKind::pen` |
| `MakeSolidBrush(COLORREF color)` | `result<handle>` | `HandleKind::brush` |
| `MakeFont(StringView face, int height, int weight = FW_NORMAL)` | `result<handle>` | `HandleKind::font` |
| `GetObject(const handle& h)` | `result<HGDIOBJ>` | pen/brush/font 的原生 GDI 对象 |

### 7.4 GDI 句柄操作（自由函数）

| 函数 | 返回 |
| --- | --- |
| `FillRect(const handle& dc, const RECT& rc, const handle& brush)` | `result<void>` |
| `TextOut(const handle& dc, int x, int y, StringView text)` | `result<void>` |
| `TextRect(const handle& dc, const RECT& rc, StringView text, unsigned format = DT_LEFT)` | `result<void>` |
| `SetTextColor(const handle& dc, COLORREF color)` | `result<void>` |
| `SetBkMode(const handle& dc, int mode)` | `result<void>` |
| `SetBkColor(const handle& dc, COLORREF color)` | `result<void>` |
| `DrawRectangle(const handle& dc, const RECT& rc)` | `result<void>` |
| `DrawLine(const handle& dc, int x1, int y1, int x2, int y2)` | `result<void>` |
| `DrawEllipse(const handle& dc, const RECT& rc)` | `result<void>` |
| `flush(const handle& backBuffer, int x = 0, int y = 0)` | `result<void>` |
| `GetDc(const handle& h)` | `result<HDC>`（device_context 或 back_buffer） |

所有绘制/状态函数会检查 `FillRect`、`TextOutW`、`DrawTextW`、`SetTextColor`、`SetBkMode`、`SetBkColor`、`Rectangle`、`MoveToEx`、`LineTo`、`Ellipse` 的返回值，失败返回 `CaptureLastError`；无效/已关闭 handle 返回错误码 6。

### 7.5 `ObjectSelector`

```cpp
ObjectSelector(const handle& dc, const handle& obj) noexcept;
~ObjectSelector();
HGDIOBJ GetOld() const noexcept;
```

参数均为 Handle（dc 为 `device_context`，obj 为 pen/brush/font）；对象内部保存 dc 与 obj 的 `handle` 副本保活，析构时自动恢复原 GDI 对象。`SelectObject` 返回 `HGDI_ERROR`/空时构造失败（`GetOld()==nullptr`），不做错误恢复。不可拷贝。

---

## 8. COM（`winpp::com`）

> 示例：[11_com_comptr.cpp](examples/11_com_comptr.cpp)

### 8.1 初始化

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `initialize()` | — | `result<void>` | `CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)` 初始化 STA；已初始化时重复调用也安全（返回 `S_FALSE` 视为成功）；失败返回 `error((unsigned long)hr, "CoInitializeEx")` | `include/winpp/com/com_ptr.hpp:23` |
| `uninitialize()` | — | `void` | `CoUninitialize` 与 `initialize()` 配对 | `include/winpp/com/com_ptr.hpp:31` |

### 8.2 `winpp::com::ComPtr<T>`

最小化 COM 智能指针：只管引用计数，不追求与 WRL 等价。可移动、不可拷贝。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `ComPtr()` | — | 空指针 | 默认构造，`m_pUnknown = nullptr` | `include/winpp/com/com_ptr.hpp:38` |
| `ComPtr(T* p)` | `p`：已有接口指针 | — | 接管指针（`explicit`，不 `AddRef`，按「接管所有权」语义使用） | `include/winpp/com/com_ptr.hpp:39` |
| `ComPtr(ComPtr&& other)` | `other`：源对象 | — | 移动构造，源指针置空 | `include/winpp/com/com_ptr.hpp:41` |
| `operator=(ComPtr&& other)` | `other`：源对象 | `ComPtr&` | 移动赋值，先释放自身再接管 | `include/winpp/com/com_ptr.hpp:43` |
| `ComPtr(const ComPtr&)` / `operator=(const ComPtr&)` | — | — | 拷贝被 `delete` | `include/winpp/com/com_ptr.hpp:52`–`:53` |
| `~ComPtr()` | — | — | 析构调用 `reset()`，`release()` | `include/winpp/com/com_ptr.hpp:55` |
| `get()` | — | `T*` | 取裸接口指针，不转移所有权 | `include/winpp/com/com_ptr.hpp:57` |
| `put()` | — | `T**` | 清空自身并返回 `&m_pUnknown`，专供「输出参数」风格的 COM 调用（如 `CoCreateInstance`） | `include/winpp/com/com_ptr.hpp:58` |
| `operator->()` | — | `T*` | 成员访问，便于 `ptr->Method()` | `include/winpp/com/com_ptr.hpp:59` |
| `operator bool()` | — | `bool` | 是否持有接口（`explicit`） | `include/winpp/com/com_ptr.hpp:60` |
| `reset(T* p = nullptr)` | `p`：新接口指针（默认空） | `void` | 释放旧接口（`release`）并接管新指针，`noexcept` | `include/winpp/com/com_ptr.hpp:62` |
| `detach()` | — | `T*` | 放弃所有权并返回裸指针，自身置空 | `include/winpp/com/com_ptr.hpp:67` |
| `create(REFCLSID clsid, REFIID iid)` | `clsid`：类 ID；`iid`：接口 ID | `result<ComPtr<T>>` | 用 `CoCreateInstance`（`CLSCTX_INPROC_SERVER`）创建对象并包装；失败返回 `error((unsigned long)hr, "CoCreateInstance")` | `include/winpp/com/com_ptr.hpp:79` |

---

## 9. IO 流（`winpp::io`）

同/异步文件与控制台 IO 流，头文件 `include/winpp/io/stream.hpp`（任务类型在 `include/winpp/io/task.hpp`），全部 inline，三形态一致。

### 9.1 句柄

- `GetConsoleIn()` / `GetConsoleOut()` / `GetConsoleErr()` → `result<handle>`（`HandleKind::console`）。内部 `InternalConsoleHandle` 记录 `HANDLE` 与方向（input/output/error），仅包装 `GetStdHandle` 返回的标准句柄，**不关闭**进程标准句柄。
- 文件流构造参数是 `HandleKind::file` 的 `handle`；流内部拷贝该句柄（引用计数保活），不额外 `CloseHandle`，流和所有副本销毁后由句柄表释放。

### 9.2 类层次

```text
Stream
├── InStream  ← 冻结输入 API
│   ├── FileInStream  ← SyncFileInStream / AsyncFileInStream
│   └── ConsoleInStream ← SyncConsoleInStream / AsyncConsoleInStream
└── OutStream ← 冻结输出 API
    ├── FileOutStream  ← SyncFileOutStream / AsyncFileOutStream
    └── ConsoleOutStream ← SyncConsoleOutStream / AsyncConsoleOutStream
```

- 构造：`SyncFileInStream(const handle& file)`、`AsyncFileInStream(const handle& file)` 等 File 版传 `HandleKind::file` 句柄；Console 版传 `GetConsoleIn/Out/Err()` 的句柄。`ConsoleInStream` 只接受 input 方向，`ConsoleOutStream` 接受 output/error 方向；句柄类别或方向不符时 `IsValid()` 为 false，操作返回错误码 6。
- `Stream`：虚析构、不可拷贝；`bool IsValid() const noexcept`、`const handle& GetHandle() const noexcept`、`result<void> flush()`（等待当前实例异步队列中已提交任务完成的队列屏障；Sync 流为空操作成功，Async 流在队尾入队无 I/O 屏障并阻塞等待；无效流返回错误码 6；不产生 I/O，区别于 `OutStream::Flush()` 的数据刷新）。
- 公共 API 全部定义在 `InStream` / `OutStream` 且非虚；派生类只实现受保护虚钩子，因此 In 类树所有类 API 相同，Out 类树所有类 API 相同。

### 9.3 `InStream` 冻结 API

| 方法 | 返回 | 说明 |
| --- | --- | --- |
| `Read(void* buffer, std::size_t size)` | `result<std::size_t>` | 同步读最多 size 字节；0 字节表示 EOF；阻塞 |
| `Read(std::size_t maxBytes)` | `result<std::vector<unsigned char>>` | 同步读最多 maxBytes 字节；EOF 返回空 vector |
| `ReadAll()` | `result<std::vector<unsigned char>>` | 同步读到 EOF |
| `ReadAsync(std::size_t maxBytes)` | `IoTask<std::vector<unsigned char>>` | 异步读最多 maxBytes 字节 |
| `ReadAllAsync()` | `IoTask<std::vector<unsigned char>>` | 异步读到 EOF |

块大小上限为 `DWORD` 最大值（约 4GB）时自动分块；`ERROR_BROKEN_PIPE` / `ERROR_HANDLE_EOF` 视为 EOF（返回 0/空）。

### 9.4 `OutStream` 冻结 API

| 方法 | 返回 | 说明 |
| --- | --- | --- |
| `Write(const void* data, std::size_t size)` | `result<std::size_t>` | 同步写一次，返回实际写入字节数（可能部分写） |
| `Write(StringView text)` | `result<std::size_t>` | 写 UTF-8 文本字节 |
| `WriteAll(const void* data, std::size_t size)` | `result<void>` | 循环写完整个缓冲区 |
| `WriteAll(StringView text)` | `result<void>` | 同上 |
| `Flush()` | `result<void>` | 文件：`FlushFileBuffers`；控制台：无操作成功 |
| `WriteAsync(std::vector<unsigned char> data)` | `IoTask<std::size_t>` | 异步写，vector 所有权移入任务 |
| `WriteAsync(StringView text)` | `IoTask<std::size_t>` | 复制文本字节到任务后异步写 |
| `WriteAllAsync(std::vector<unsigned char> data)` | `IoTask<void>` | 异步循环写完 |
| `WriteAllAsync(StringView text)` | `IoTask<void>` | 复制文本字节后异步循环写完 |
| `FlushAsync()` | `IoTask<void>` | 异步刷新（排在之前所有写操作之后） |

### 9.5 Sync / Async 语义

- **Sync**：直接调用 `ReadFile` / `WriteFile`（File 与 Console 同一套 Win32 路径）；`*Async` 方法在当前线程立即执行并返回已完成任务。
- **Async**：每个流持有一个 `SerialQueue`，操作进入全局 `ThreadPool`（线程数 `clamp(hardware_concurrency, 4, 16)`，惰性创建、进程级单例）并**按提交顺序串行执行**。任务/队列持有句柄副本，流对象先销毁也不会中断已提交操作（`handle` 保活文件）。Async 流上的阻塞方法（`Read`/`Write`/`Flush` 等）同样进入该队列并等待，因此与 `*Async` 混用时保持顺序。控制台输出 `Flush` 在队列中作为屏障执行（无系统调用）。
- `WriteAsync` 不等待：返回 `IoTask`；`ReadAsync` 返回自有 `vector` 所有权，无调用方缓冲区生命周期问题。

### 9.6 `Stream::flush()` 队列屏障

```cpp
result<void> Stream::flush();
```

- 用于显式等待当前流实例的串行队列中**调用前已提交**的所有异步任务完成；实现是在队尾插入一个只完成 `TaskState<void>` 的无 I/O 任务并等待它，因此队列中排在它前面的所有任务（包括正在执行的任务）完成后它才返回。
- 等待范围是本次屏障之前的任务；在 `flush()` 调用并发提交、排在屏障之后的任务不在本次等待范围内。
- Sync 流没有异步队列：有效句柄上 `flush()` 立即成功；无效流（构造校验失败或句柄失效）返回错误码 6。
- 与 `OutStream::Flush()` / `FlushAsync()` 的区别：`Flush`/`FlushAsync` 是数据刷新（文件 `FlushFileBuffers`，控制台无操作）；`flush()` 只等待队列排空，不调用任何 I/O。Async Out 的 `Flush()` 自身也排在其前面的写任务之后，所以隐含等待这些写任务完成。
- 控制台输入 Async 流上若有阻塞读任务，`flush()` 会等到该读任务结束（输入/EOF）。

### 9.7 `IoTask<T>`

```cpp
template <class T> class IoTask {
public:
    IoTask() noexcept;                 // 无效任务
    bool IsValid() const noexcept;
    bool IsReady() const noexcept;
    bool WaitFor(unsigned long timeout_ms);   // 超时返回 false；不取消任务
    WINPP_NODISCARD result<T> Wait();         // 阻塞到完成并取走结果
    WINPP_NODISCARD result<T> Get();          // 同 Wait
};
```

- 可拷贝（共享同一任务状态），**单消费**：首次 `Wait()` 取走结果，后续 `Wait()` 返回 `taskConsumed` 错误（`WinPPErrorCode::taskConsumed`）；无效任务 `Wait()` 返回 `invalidTask`。
- 任务未完成前 `Wait()` 无限阻塞；`WaitFor` 只轮询/限时等待，不取消底层 ReadFile/WriteFile；没有取消令牌。`IoTask<void>` 用于 `FlushAsync` / `WriteAllAsync`。

### 9.8 错误与限制

- 构造时传入无效句柄/错 kind/错方向：流 `IsValid()==false`，所有操作返回错误码 6；`Write`/`Read` 空缓冲区（size 0）返回成功 0。
- `WriteAll` 若某次写入 0 字节且未到 EOF/完成，返回 `error(29, ...)`（`ERROR_WRITE_FAULT`）避免死循环。
- 异步任务工作线程中的极端分配失败返回 `error(8, ...)`（`ERROR_NOT_ENOUGH_MEMORY`）。
- 不提供 `CancelIo`/取消令牌/超时终止；阻塞在控制台输入的异步任务会占用一个线程池线程直到输入/EOF。同一文件句柄若同时被一个 In 流和一个 Out 流并发使用，两个流各自串行队列之间不保序（建议同一句柄只挂一个方向的流）。
- `ReadAll`/`ReadAllAsync` 在读控制台 stdin 时直到 EOF（Ctrl+Z）才返回。

---

## 10. 网络（`winpp::net`）

头文件 `include/winpp/net/socket.hpp`（实现 `include/winpp/detail/socket.inl` / `src/socket.cpp`），Winsock 2 封装，需链接 `ws2_32`。

### 10.1 句柄与初始化

- `OpenSocket` / `AcceptSocket` 返回 `result<handle>`，`HandleKind::socket`；`InternalSocketHandle` 拥有 `SOCKET`，最后一个 handle 副本释放时 `closesocket`。
- `WinsockState` 内部引用计数：创建 socket / DNS 解析获取租约时自动 `WSAStartup(MAKEWORD(2,2))`，最后一个租约释放时 `WSACleanup`；调用方无需手动初始化。
- Winsock 调用失败使用 `WSAGetLastError()` 作为 `error.code`；无效/错 kind 的 handle 返回错误码 6；空 host / 无效 Endpoint / 空缓冲区 / 非法选项长度返回 87。

### 10.2 类型

- `AddressFamily`：`unspecified`（AF_UNSPEC）、`inet`、`inet6`。
- `SocketType`：`stream`、`datagram`、`raw`。
- `Protocol`：`unspecified`（0）、`tcp`、`udp`。
- `ShutdownHow`：`receive`、`send`、`both`。
- `Endpoint`：`sockaddr_storage storage` + `int length`；`IsValid()`；`EndpointFamily` / `EndpointPort` / `EndpointHost` 读取；`ResolveHost`、`GetSocketLocalEndpoint`、`GetSocketPeerEndpoint` 产生。

### 10.3 函数

| 分类 | 函数 |
| --- | --- |
| 创建 | `OpenSocket(family, type, protocol = unspecified)` |
| 绑定/监听/接受/连接 | `BindSocket(sock, host, port)` / `BindSocket(sock, endpoint)`、`ListenSocket(sock, backlog = SOMAXCONN)`、`AcceptSocket(listener)`、`ConnectSocket(sock, host, port)` / `ConnectSocket(sock, endpoint)` |
| 流式收发 | `SendSocket(sock, data, size, flags = 0)`（返回实际发送字节数，可能部分）、`SendAllSocket(sock, data, size)`（循环写完）、`ReceiveSocket(sock, buffer, size, flags = 0)`（0 表示流式对端关闭） |
| UDP | `SendToSocket(sock, data, size, peer, flags = 0)`、`ReceiveFromSocket(sock, buffer, size, peer, flags = 0)` |
| 半关闭 | `ShutdownSocket(sock, how = both)` |
| 选项 | `SetSocketOption(sock, level, option, value, length)`、`GetSocketOption(sock, level, option, length)`、`SetSocketTimeout(sock, timeout_ms, receive = true)`（0=不超时）、`SetSocketNonBlocking`、`SetSocketReuseAddress`、`SetSocketNoDelay` |
| 端点/解析 | `GetSocketLocalEndpoint`、`GetSocketPeerEndpoint`、`ResolveHost(host, port, family = unspecified, type = stream)`、`EndpointFamily`、`EndpointPort`、`EndpointHost`（numeric host） |
| 原生句柄 | `SocketGetNative(sock) -> result<SOCKET>`（调用方不得自行 `closesocket`） |

- `BindSocket` 的 host 为空表示任意本地地址（`AI_PASSIVE`）；`ConnectSocket` 的 host 不能为空。
- `ResolveHost` / `ConnectSocket` 内部 `getaddrinfo`：解析失败返回 getaddrinfo 错误码；`Bind`/`Connect` 遍历候选地址直到成功，全部失败返回最后一次 Winsock 错误。
- 发送/接收缓冲区大小超过 `INT_MAX` 时单次调用自动截到 `INT_MAX`；`SendAllSocket` 循环处理部分写，若写入 0 字节返回 `WSAECONNRESET` 语义错误。
- 当前为常用 Winsock TCP/UDP 同步封装（可切非阻塞），不包含 Overlapped/IOCP 异步、WinHTTP/WinInet、TLS、证书、多播辅助封装。`SendSocket`/`ReceiveSocket` 不自动重试 `WSAEWOULDBLOCK`，非阻塞场景由调用方处理。
- 网络测试（`tests/test_net.cpp`）已通过：DNS/端点、TCP 回环、UDP 数据报与错误路径。

---

## 11. 错误码与错误上下文速查

库内部直接产生的 `error`（非 `GetLastError()` 透传）常用以下错误码：

| 错误码 | 含义 | 出现位置 |
| --- | --- | --- |
| `2` | `ERROR_FILE_NOT_FOUND` | `IsNotFound()` 判定；文件打开失败时由 `CreateFileW` 返回 |
| `5` | `ERROR_ACCESS_DENIED` | `IsAccessDenied()` 判定 |
| `6` | `ERROR_INVALID_HANDLE` | 无效句柄上的 `file::ReadAll` / `write` / `GetSize`、`key::get*` / `Set*` / `remove*`、`process::wait` 等 |
| `87` | `ERROR_INVALID_PARAMETER` | `BackBuffer::create` 参数非法 |
| `183` | `ERROR_ALREADY_EXISTS` | `IsAlreadyExists()` 判定 |
| `203` | `ERROR_ENVVAR_NOT_FOUND` | `sys::GetEnv` 变量不存在 |
| `0` | 无 Win32 来源 | 类型不符（如注册表值不是字符串/DWORD）、剪贴板无文本等纯逻辑错误 |

`error::context` 常见取值：`CreateFileW`、`ReadFile`、`WriteFile`、`GetFileSizeEx`、`GetFullPathNameW`、`DeleteFileW`、`SHGetFolderPathW`、`CreateProcessW`、`CreatePipe`、`GetExitCodeProcess`、`RegOpenKeyExW`、`RegCreateKeyExW`、`RegQueryValueExW`、`RegSetValueExW`、`RegDeleteValueW`、`RegDeleteKeyW`、`RegDeleteTreeW`、`GetEnvironmentVariableW`、`SetEnvironmentVariableW`、`OpenClipboard`、`GlobalAlloc`、`GlobalLock`、`SetClipboardData`、`RegisterClassExW`、`CreateWindowExW`、`GetDC`、`CreateCompatibleDC`、`CreateCompatibleBitmap`、`CreatePen`、`CreateSolidBrush`、`CreateFontW`、`CoInitializeEx`、`CoCreateInstance`、`Shell_NotifyIconW(NIM_ADD)`，以及方法名形式的 `file::ReadAll`、`key::GetString`、`process::wait`、`BackBuffer::create` 等。

---

## 12. 使用注意

> **统一 Handle**：创建函数返回 `result<handle>`；所有操作自由函数都核对 `Handle.kind` 与内部表项，再取 `InternalXXHandle`。拷贝 `handle` 共享同一资源（引用计数），最后一个副本析构时释放；`winpp::close(h)` 提前放弃当前引用，`winpp::IsValid(h)` 检查有效性。COM `ComPtr<T>` 仍是带类型引用计数智能指针，不进入句柄表。

1. **`result` 成功/失败判定必须显式做**：失败时 `value()` 会 `std::terminate()`，不是抛异常。
2. **参数默认值里的宏依赖 `windows.h`**：`MakePen` / `MakeFont` / `ShowMessageBox` 的默认实参用了 `PS_SOLID` / `FW_NORMAL` / `MB_*`，包含对应头文件时 Windows 头已被引入，无需额外处理。
3. **`join` 不处理 `..` 与重复分隔符**，需要规范化请配合 `fs::GetFullPath`。
4. **`sys::run` 的输出是原始字节**，代码页转换由调用方负责。
5. **`process::spawn` 的 `capture_*` 被忽略**，需要捕获输出请用 `sys::run`。
6. **`window` / `control` / `DeviceContext` / `TrayIcon` 均不可拷贝**，需要转移时用 `std::move`。
7. **`gdi::DeviceContext::borrow(HDC)` 是借用语义（返回可失败的 Handle）**：借来的 DC 析构不释放，DC 生命周期由调用方管理（如 `EndPaint` 之后不要再使用）。
8. **`gdi::GetDc(backBufferHandle)` 返回内存 DC 的原始 HDC**；绘制前需用 `gdi::DeviceContext::borrow` 包成 device_context Handle（或直接调用 Win32 函数）。
9. **`ui::MessageLoop()` / `ui::run(windowHandle)` 需要当前线程是 GUI 线程**，且 `WM_QUIT` 之前的消息都会被 `TranslateMessage` 处理。
10. **`com::initialize()` 是进程内 STA 初始化**：每个线程各调用一次、配对 `uninitialize()`。
11. **统一 Handle**：资源创建函数返回 `result<handle>`；操作函数第一参数为 `const handle&`，内部按 `Handle.kind` 核对表项后再调用对应 `InternalXXHandle`。旧具体类型（`fs::file`、`ui::window` 等）仅作为内部实现保留。

---

## 13. 函数索引

> 按字母序汇总全部公开函数/成员，便于快速定位；参数与返回值见各章节正文。

| 函数 | 章节 | 位置 |
| --- | --- | --- |
| `add`（TrayIcon） | 6.7 | `include/winpp/ui/tray.hpp:31` |
| `AddItem`（ListBox） | 6.4 | `include/winpp/ui/controls.hpp:65` |
| `AndThen`（result） | 2.3 / 2.4 | `include/winpp/core/result.hpp:97`（有值）· `:144`（void） |
| `BackBuffer::create` | 7.2 | `include/winpp/gdi/dc.hpp:76` |
| `BasicHandle`（构造/移动/析构） | 2.7 | `include/winpp/core/handle.hpp:18`–`:32` |
| `button::create` | 6.4 | `include/winpp/ui/controls.hpp:51` |
| `CaptureLastError` | 2.2 | `include/winpp/core/error.hpp:47` |
| `ComPtr`（构造/移动/析构） | 8.2 | `include/winpp/com/com_ptr.hpp:38`–`:55` |
| `com::create` | 8.2 | `include/winpp/com/com_ptr.hpp:79` |
| `com::initialize` / `uninitialize` | 8.1 | `include/winpp/com/com_ptr.hpp:23` / `:31` |
| `control`（构造/移动/析构） | 6.4 | `include/winpp/ui/controls.hpp:28`–`:33` |
| `create`（key） | 5.1 | `include/winpp/sys/registry.hpp:37` |
| `CreateCompatible`（DeviceContext） | 7.1 | `include/winpp/gdi/dc.hpp:45` |
| `DeviceContext`（构造/移动/析构） | 7.1 | `include/winpp/gdi/dc.hpp:26`–`:33` |
| `DeviceContext::borrow` | 7.1 | `include/winpp/gdi/dc.hpp:39` |
| `DeviceContext::FromWindow` | 7.1 | `include/winpp/gdi/dc.hpp:42` |
| `DeviceContext::release` | 7.1 | `include/winpp/gdi/dc.hpp:47` |
| `DeviceContext::FillRect` / `TextOut` / `TextRect` | 7.1 | `include/winpp/gdi/dc.hpp:50`–`:52` |
| `DeviceContext::SetTextColor` / `SetBkMode` / `SetBkColor` | 7.1 | `include/winpp/gdi/dc.hpp:53`–`:55` |
| `DeviceContext::DrawRectangle` / `DrawLine` / `DrawEllipse` | 7.1 | `include/winpp/gdi/dc.hpp:56`–`:58` |
| `detach`（ComPtr） | 8.2 | `include/winpp/com/com_ptr.hpp:67` |
| `edit::create` | 6.4 | `include/winpp/ui/controls.hpp:57` |
| `EnableDpiAwareness` | 6.6 | `include/winpp/ui/dpi.hpp:20` |
| `error`（构造/`message`） | 2.1 | `include/winpp/core/error.hpp:26`–`:35` |
| `ExpandEnv` | 5.2 | `include/winpp/sys/env.hpp:20` |
| `fail` | 2.5 | `include/winpp/core/result.hpp:163` |
| `file`（构造/移动/析构） | 3.2 | `include/winpp/fs/file.hpp:32`–`:44` |
| `file::ReadText` / `ReadAll` / `write` / `GetSize` | 3.2 | `include/winpp/fs/file.hpp:51` / `:54` / `:57` / `:59` |
| `flush`（BackBuffer） | 7.2 | `include/winpp/gdi/dc.hpp:81` |
| `FormatTime` | 5.3 | `include/winpp/sys/time.hpp:30` |
| `FormatWin32Message` | 2.2 | `include/winpp/core/error.hpp:19` |
| `GetClipboardText` | 6.8 | `include/winpp/ui/clipboard.hpp:15` |
| `GetCount`（ListBox） | 6.4 | `include/winpp/ui/controls.hpp:66` |
| `GetDword` / `SetDword`（key） | 5.1 | `include/winpp/sys/registry.hpp:41` / `:44` |
| `GetEnv` | 5.2 | `include/winpp/sys/env.hpp:15` |
| `GetFullPath` | 3.4 | `include/winpp/fs/path.hpp:19` |
| `GetItem`（ListBox） | 6.4 | `include/winpp/ui/controls.hpp:67` |
| `GetKnownFolder` | 3.4 | `include/winpp/fs/path.hpp:28` |
| `GetOld`（ObjectSelector） | 7.3 | `include/winpp/gdi/objects.hpp:45` |
| `GetSelection` / `SetSelection`（ListBox） | 6.4 | `include/winpp/ui/controls.hpp:68`–`:69` |
| `GetString` / `SetString`（key） | 5.1 | `include/winpp/sys/registry.hpp:40` / `:43` |
| `GetText` / `SetText`（control） | 6.4 | `include/winpp/ui/controls.hpp:39` / `:38` |
| `GetWindowDpi` | 6.6 | `include/winpp/ui/dpi.hpp:23` |
| `hide`（window / control） | 6.2 / 6.4 | `include/winpp/ui/window.hpp:56` / `include/winpp/ui/controls.hpp:42` |
| `initialize` | 8.1 | `include/winpp/com/com_ptr.hpp:23` |
| `IsAccessDenied` / `IsAlreadyExists` / `IsNotFound` | 2.2 | `include/winpp/core/error.hpp:50`–`:52` |
| `IsAdded`（TrayIcon） | 6.7 | `include/winpp/ui/tray.hpp:36` |
| `join` | 3.4 | `include/winpp/fs/path.hpp:16` |
| `key`（构造/移动/析构） | 5.1 | `include/winpp/sys/registry.hpp:20`–`:27` |
| `kill`（process） | 4.4 | `include/winpp/sys/process.hpp:57` |
| `ListBox::create` | 6.4 | `include/winpp/ui/controls.hpp:63` |
| `MakeFont` / `MakePen` / `MakeSolidBrush` | 7.3 | `include/winpp/gdi/objects.hpp:28` / `:26` / `:27` |
| `map`（result） | 2.3 | `include/winpp/core/result.hpp:88` |
| `message`（error） | 2.1 | `include/winpp/core/error.hpp:35` |
| `MessageLoop` | 6.3 | `include/winpp/ui/window.hpp:76` |
| `NowLocal` / `NowUtc` | 5.3 | `include/winpp/sys/time.hpp:23`–`:24` |
| `NowUnixMillis` | 5.3 | `include/winpp/sys/time.hpp:27` |
| `ObjectSelector`（构造/析构/`GetOld`） | 7.3 | `include/winpp/gdi/objects.hpp:34`–`:45` |
| `off` / `on`（window） | 6.2 | `include/winpp/ui/window.hpp:61`–`:62` |
| `Ok` | 2.5 | `include/winpp/core/result.hpp:159` |
| `open`（fs） | 3.3 | `include/winpp/fs/file.hpp:66` |
| `open`（key） | 5.1 | `include/winpp/sys/registry.hpp:33` |
| `operator bool`（error / result / BasicHandle / ComPtr） | 2.1 / 2.3 / 2.7 / 8.2 | 各类内 |
| `process`（构造/移动/析构） | 4.4 | `include/winpp/sys/process.hpp:41`–`:46` |
| `process::spawn` / `wait` / `kill` | 4.4 | `include/winpp/sys/process.hpp:49` / `:55` / `:57` |
| `process::GetCapturedStdout` / `GetCapturedStderr` | 4.4 | `include/winpp/sys/process.hpp:60`–`:61` |
| `remove`（fs） | 3.4 | `include/winpp/fs/path.hpp:25` |
| `remove`（TrayIcon） | 6.7 | `include/winpp/ui/tray.hpp:33` |
| `RemoveSubkey` / `RemoveTree` / `RemoveValue`（key） | 5.1 | `include/winpp/sys/registry.hpp:47` / `:48` / `:46` |
| `run`（sys） | 4.3 | `include/winpp/sys/process.hpp:37` |
| `run`（window） | 6.2 | `include/winpp/ui/window.hpp:65` |
| `SetClipboardText` | 6.8 | `include/winpp/ui/clipboard.hpp:16` |
| `SetEnabled`（control） | 6.4 | `include/winpp/ui/controls.hpp:40` |
| `SetEnv` / `UnsetEnv` | 5.2 | `include/winpp/sys/env.hpp:16`–`:17` |
| `SetTitle`（window） | 6.2 | `include/winpp/ui/window.hpp:58` |
| `SetTooltip`（TrayIcon） | 6.7 | `include/winpp/ui/tray.hpp:34` |
| `show`（window / control） | 6.2 / 6.4 | `include/winpp/ui/window.hpp:55` / `include/winpp/ui/controls.hpp:41` |
| `ShowMessageBox` | 6.5 | `include/winpp/ui/dialog.hpp:20` |
| `ToUtf8` / `ToWide` | 2.9 | `include/winpp/core/string.hpp:15`–`:16` |
| `TrayIcon`（构造/析构/`add`/`remove`/`SetTooltip`/`IsAdded`） | 6.7 | `include/winpp/ui/tray.hpp:24`–`:36` |
| `value` / `ValueOr` / `HasValue` / `error`（result） | 2.3 | `include/winpp/core/result.hpp:71`–`:82` |
| `WideString` / `c_str` / `str` | 2.9 | `include/winpp/core/string.hpp:22`–`:27` |
| `window`（构造/移动/析构） | 6.2 | `include/winpp/ui/window.hpp:43`–`:48` |
| `window::create` | 6.2 | `include/winpp/ui/window.hpp:50` |
| `window::wnd_proc` / `dispatch`（私有） | 6.2 | `include/winpp/ui/window.hpp:68`–`:69` |
| `WINPP_TRY` / `WINPP_TRY_VOID` | 2.6 | `include/winpp/core/check.hpp:22` / `:29` |
| `BasicStringView` 成员 | 1.3 | `include/winpp/compat/shims.hpp:48`（类定义） |
| `span` 成员 | 1.3 | `include/winpp/compat/shims.hpp:144`（类定义） |
