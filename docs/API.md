# WinAPI++ API 文档（逐函数参考）

> 版本：v0.1.0（CMake 工程版本）· 覆盖 M0–M7 全部已实现接口 · 对应提交 `90cc423` · 最后更新：2026-12-24
>
> 本文是**逐函数参考**：每个公开函数都给出参数、返回值、作用与位置。
> 按主题阅读的综述见根目录 [api_Interface.md](../api_Interface.md)；设计动机见 [Plan0.md](../Plan0.md)。
>
> **注意**：本版已按 Plan0 §7 命名规范全面更新：类型/函数单单词小写、多词大驼峰；成员与参数使用匈牙利式前缀。旧版（`snake_case`）接口的迁移对照见 §0.6。

> **单文件版**：根目录 `WinAPIplus.h` 合并了全部公共头与 `detail/*.inl`，强制 header-only，可直接拷贝到任意目录 `#include "WinAPIplus.h"` 使用（MinGW C++11/17/23、MSVC C++17），API 与 `include/winpp/winpp.hpp` 完全一致。修改库后运行 `python scripts/gen_single_header.py` 重新生成。
>
> **示例**：按模块整理的 12 个可编译示例见 [APIExamples.md](APIExamples.md)，源码位于 `docs/examples/`（每个文件是独立控制台程序，编译命令见文件头）；本文 §0.7 是示例索引，各章开头也给出了对应示例链接。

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
| `BasicStringView(const std::basic_string<...>&)` | `s`：任意 `basic_string` | — | 从 `std::string` / `std::wstring` 隐式构造 | `include/winpp/compat/shims.hpp:61` |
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
| `unsigned long code` | — | 字段 | Win32 错误码；`0` 表示没有 Win32 来源 | `include/winpp/core/error.hpp:22` |
| `std::error_code Sys` | — | 字段 | 可选的 `std::error_code` 来源 | `include/winpp/core/error.hpp:23` |
| `StringView context` | — | 字段 | 出错位置，例如 `"CreateFileW"` | `include/winpp/core/error.hpp:24` |
| `error()` | — | 空错误 | 默认构造：`code=0`、无 `Sys`，即「无错误」 | `include/winpp/core/error.hpp:26` |
| `error(unsigned long c, StringView ctx = {})` | `c`：Win32 错误码；`ctx`：出错位置 | — | 从 Win32 错误码构造（隐式，便于 `return winpp::CaptureLastError(...)`） | `include/winpp/core/error.hpp:28` |
| `error(std::error_code ec, StringView ctx = {})` | `ec`：标准错误码；`ctx`：出错位置 | — | 从 `std::error_code` 构造（`explicit`） | `include/winpp/core/error.hpp:31` |
| `message()` | — | `std::string` | 延迟格式化为 UTF-8 人类可读消息：优先 `code`，其次 `Sys`，都没有返回空串 | `include/winpp/core/error.hpp:35` |
| `operator bool()` | — | `bool` | 是否有错误（`code != 0` 或 `Sys` 有效），`explicit` | `include/winpp/core/error.hpp:41` |

### 2.2 错误相关自由函数

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `FormatWin32Message(unsigned long code)` | `code`：Win32 错误码 | `std::string` | 调用 `FormatMessageW` 取系统消息并转 UTF-8，去掉尾部 `\r`/`\n`；查不到时返回 `"未知错误（Win32 错误码 N）"` | 声明 `include/winpp/core/error.hpp:19` · 实现 `include/winpp/detail/error.inl:18` |
| `CaptureLastError(StringView context = {})` | `context`：出错位置标签 | `winpp::error` | 读取当前线程 `GetLastError()` 并封装成 `error`，`noexcept` | 声明 `include/winpp/core/error.hpp:47` · 实现 `include/winpp/detail/error.inl:40` |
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

### 2.9 字符串转换（`string.hpp`）

| 函数/成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `ToUtf8(WStringView w)` | `w`：UTF-16 宽字符串视图 | `std::string` | 用 `WideCharToMultiByte(CP_UTF8)` 转 UTF-8；空输入或转换失败返回空串 | 声明 `include/winpp/core/string.hpp:15` · 实现 `include/winpp/detail/string.inl:17` |
| `ToWide(StringView u8)` | `u8`：UTF-8 字符串视图 | `std::wstring` | 用 `MultiByteToWideChar(CP_UTF8)` 转 UTF-16；空输入或转换失败返回空串 | 声明 `include/winpp/core/string.hpp:16` · 实现 `include/winpp/detail/string.inl:34` |
| `WideString(StringView u8)` | `u8`：UTF-8 文本 | — | 轻量适配器构造，内部完成一次 UTF-8 → UTF-16 转换并持有结果 | `include/winpp/core/string.hpp:22` |
| `c_str()` | — | `const wchar_t*` | 取转换结果的 NUL 结尾指针，生命周期跟随 `WideString` 对象 | `include/winpp/core/string.hpp:24` |
| `operator const wchar_t*()` | — | `const wchar_t*` | 隐式转换，调用 Win32 `*W` API 时无需 `.c_str()` | `include/winpp/core/string.hpp:25` |
| `str()` | — | `const std::wstring&` | 取内部 `std::wstring`，可读长度 | `include/winpp/core/string.hpp:27` |

---

## 3. 文件系统（`winpp::fs`）

> 示例：[04_fs_file_path.cpp](examples/04_fs_file_path.cpp)

### 3.1 `fs::access`

打开模式枚举（**类型名与 `read_write` 尚未按规范改名**，以源码为准）。

| 枚举值 | 含义 | 位置 |
| --- | --- | --- |
| `access::read` | 只读打开，文件不存在则失败（`OPEN_EXISTING`） | `include/winpp/fs/file.hpp:25`（枚举定义见 `:24`–`:28`） |
| `access::write` | 只写打开，不存在则创建、存在则**截断**（`CREATE_ALWAYS`） | `include/winpp/fs/file.hpp:26` |
| `access::read_write` | 读写打开，不存在则创建、存在则保留内容（`OPEN_ALWAYS`） | `include/winpp/fs/file.hpp:27` |

### 3.2 `winpp::fs::file`

RAII 包装的 `HANDLE`，只可移动；所有读写返回 `result<T>`，失败信息带 Win32 错误码。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `file()` | — | 无效文件对象 | 默认构造 | `include/winpp/fs/file.hpp:32` |
| `file(HANDLE h)` | `h`：原始文件句柄 | — | 接管句柄（`explicit`） | `include/winpp/fs/file.hpp:33` |
| `file(file&& other)` | `other`：源文件对象 | — | 移动构造，转移句柄 | `include/winpp/fs/file.hpp:35` |
| `operator=(file&& other)` | `other`：源文件对象 | `file&` | 移动赋值 | `include/winpp/fs/file.hpp:36` |
| `file(const file&)` / `operator=(const file&)` | — | — | 拷贝被 `delete` | `include/winpp/fs/file.hpp:41`–`:42` |
| `~file()` | — | — | 析构，内部 `FileHandle` 关闭句柄 | `include/winpp/fs/file.hpp:44` |
| `IsValid()` | — | `bool` | 句柄是否有效 | `include/winpp/fs/file.hpp:46` |
| `GetNative()` | — | `HANDLE` | 取原始句柄 | `include/winpp/fs/file.hpp:47` |
| `close()` | — | `void` | 主动关闭（`reset`），`noexcept` | `include/winpp/fs/file.hpp:48` |
| `ReadText()` | — | `result<std::string>` | 从当前位置读整个文件为 UTF-8 文本：自动识别并剥离 UTF-8 BOM、UTF-16 LE/BE BOM（UTF-16 会转码），无 BOM 时按原始字节当作 UTF-8 返回；空文件返回空串 | 声明 `include/winpp/fs/file.hpp:51` · 实现 `include/winpp/detail/fs.inl:45` |
| `ReadAll()` | — | `result<std::vector<unsigned char>>` | 从当前位置读整个文件为原始字节；`GetFileSizeEx` 确定大小并循环 `ReadFile` 直到读完；空文件返回空 vector；句柄无效时报 `ERROR_INVALID_HANDLE`(6) | 声明 `include/winpp/fs/file.hpp:54` · 实现 `include/winpp/detail/fs.inl:22` |
| `write(StringView data)` | `data`：UTF-8 文本 | `result<void>` | 从当前位置开始循环 `WriteFile` 写完整个 `data`；句柄无效时报 `ERROR_INVALID_HANDLE`(6) | 声明 `include/winpp/fs/file.hpp:57` · 实现 `include/winpp/detail/fs.inl:79` |
| `GetSize()` | — | `result<unsigned long long>` | 取文件字节数（`GetFileSizeEx`）；句柄无效时报错 | 声明 `include/winpp/fs/file.hpp:59` · 实现 `include/winpp/detail/fs.inl:94` |

### 3.3 `fs::open`

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `open(StringView path, access acc)` | `path`：UTF-8 路径；`acc`：打开模式 | `result<file>` | 用 `CreateFileW` 打开文件，共享模式为 `FILE_SHARE_READ`；按 `acc` 选择访问权限与 `OPEN_EXISTING` / `CREATE_ALWAYS` / `OPEN_ALWAYS`；失败返回 `CaptureLastError("CreateFileW")` | 声明 `include/winpp/fs/file.hpp:66` · 实现 `include/winpp/detail/fs.inl:103` |

### 3.4 路径工具（`path.hpp`）

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `join(StringView a, StringView b)` | `a`：基础路径；`b`：追加路径 | `std::string` | 拼接路径：`a` 为空直接返回 `b`，`b` 为空返回 `a`；`b` 以盘符（`C:`）或 UNC（`\\`）开头时**直接返回 `b`**；否则在中间补一个 `\`（`a` 已以 `\` 或 `/` 结尾则不补） | 声明 `include/winpp/fs/path.hpp:16` · 实现 `include/winpp/detail/path.inl:20` |
| `GetFullPath(StringView p)` | `p`：任意路径 | `result<std::string>` | 用 `GetFullPathNameW` 展开为绝对路径（含当前目录、`..` 规范化）；失败返回 `CaptureLastError("GetFullPathNameW")` | 声明 `include/winpp/fs/path.hpp:19` · 实现 `include/winpp/detail/path.inl:35` |
| `exists(StringView p)` | `p`：路径 | `bool` | 文件或目录是否存在（`GetFileAttributesW != INVALID_FILE_ATTRIBUTES`），不区分文件/目录 | 声明 `include/winpp/fs/path.hpp:22` · 实现 `include/winpp/detail/path.inl:47` |
| `remove(StringView p)` | `p`：文件路径 | `result<void>` | 删除文件（`DeleteFileW`）；目录不会被删除，失败返回 `CaptureLastError("DeleteFileW")` | 声明 `include/winpp/fs/path.hpp:25` · 实现 `include/winpp/detail/path.inl:52` |
| `GetKnownFolder(int csidl)` | `csidl`：`CSIDL_*` 常量（如 `CSIDL_APPDATA`、`CSIDL_LOCAL_APPDATA`、`CSIDL_PROFILE`） | `result<std::string>` | 用 `SHGetFolderPathW` 获取系统已知文件夹的 UTF-8 路径（是否带末尾反斜杠取决于系统返回，通常不带） | 声明 `include/winpp/fs/path.hpp:28` · 实现 `include/winpp/detail/path.inl:58` |

---

## 4. 进程（`winpp::sys`）

> 示例：[05_sys_process.cpp](examples/05_sys_process.cpp)

### 4.1 `ProcessOptions`

| 字段 | 类型 | 含义 | 位置 |
| --- | --- | --- | --- |
| `command_line` | `StringView` | 完整命令行（含程序名），UTF-8；内部转 UTF-16 传给 `CreateProcessW` | `include/winpp/sys/process.hpp:24` |
| `working_dir` | `StringView` | 工作目录；空表示继承当前进程目录 | `include/winpp/sys/process.hpp:25` |
| `capture_stdout` | `bool` | 是否捕获标准输出（仅 `run()` 生效） | `include/winpp/sys/process.hpp:26` |
| `capture_stderr` | `bool` | 是否捕获标准错误（仅 `run()` 生效） | `include/winpp/sys/process.hpp:27` |

### 4.2 `ProcessResult`

| 字段 | 类型 | 含义 | 位置 |
| --- | --- | --- | --- |
| `exit_code` | `unsigned long` | 子进程退出码（`GetExitCodeProcess`） | `include/winpp/sys/process.hpp:31` |
| `out` | `std::string` | 捕获到的 stdout 原始字节（仅在 `capture_stdout` 时有内容） | `include/winpp/sys/process.hpp:32` |
| `err` | `std::string` | 捕获到的 stderr 原始字节（仅在 `capture_stderr` 时有内容；若只开了 stdout 捕获，`run` 会把 stderr 接到同一个管道，见 `include/winpp/detail/process.inl:90`） | `include/winpp/sys/process.hpp:33` |

### 4.3 `sys::run`

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `run(const ProcessOptions& opts)` | `opts`：启动参数 | `result<ProcessResult>` | 同步执行并等待结束：按需创建 stdout/stderr 管道，`CreateProcessW`（`CREATE_NO_WINDOW`）启动子进程，两个后台线程分别 `drain` 管道避免互锁，`WaitForSingleObject(INFINITE)` 后取退出码并关闭句柄；启动失败返回 `CaptureLastError("CreateProcessW")`，建管道失败返回 `CaptureLastError("CreatePipe")` | 声明 `include/winpp/sys/process.hpp:37` · 实现 `include/winpp/detail/process.inl:60` |

> 输出是**原始字节**，不做代码页转换；`cmd /c echo 中文` 这类 OEM 代码页输出需自行用 `MultiByteToWideChar(CP_OEMCP, ...)` 转码。

### 4.4 `winpp::sys::process`

异步进程句柄：`spawn` 只启动不等待，之后可 `wait` / `kill`。可移动、不可拷贝。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `process()` | — | 无效对象 | 默认构造，`m_hProcess` / `m_hThread` 置空 | 声明 `include/winpp/sys/process.hpp:41` · 实现 `include/winpp/detail/process.inl:151` |
| `process(process&& other)` | `other`：源对象 | — | 移动构造，转移两个句柄与捕获缓冲 | 声明 `include/winpp/sys/process.hpp:42` · 实现 `include/winpp/detail/process.inl:153` |
| `operator=(process&& other)` | `other`：源对象 | `process&` | 移动赋值，先关闭自身句柄再接管 | 声明 `include/winpp/sys/process.hpp:43` · 实现 `include/winpp/detail/process.inl:162` |
| `process(const process&)` / `operator=(const process&)` | — | — | 拷贝被 `delete` | `include/winpp/sys/process.hpp:44`–`:45` |
| `~process()` | — | — | 析构，关闭进程与线程句柄（**不会**终止进程） | 声明 `include/winpp/sys/process.hpp:46` · 实现 `include/winpp/detail/process.inl:176` |
| `spawn(const ProcessOptions& opts)` | `opts`：启动参数 | `result<process>` | 异步启动进程（`CreateProcessW` + `CREATE_NO_WINDOW`），不等待、不捕获输出（`capture_*` 被忽略） | 声明 `include/winpp/sys/process.hpp:49` · 实现 `include/winpp/detail/process.inl:185` |
| `IsValid()` | — | `bool` | 是否持有有效进程句柄 | 声明 `include/winpp/sys/process.hpp:51` · 实现 `include/winpp/detail/process.inl:181` |
| `GetNative()` | — | `HANDLE` | 取进程句柄 | 声明 `include/winpp/sys/process.hpp:52` · 实现 `include/winpp/detail/process.inl:183` |
| `wait()` | — | `result<unsigned long>` | 阻塞等待进程结束并返回退出码；句柄为空时报 `ERROR_INVALID_HANDLE`(6)，`GetExitCodeProcess` 失败返回 `CaptureLastError` | 声明 `include/winpp/sys/process.hpp:55` · 实现 `include/winpp/detail/process.inl:207` |
| `kill(unsigned long exit_code = 1)` | `exit_code`：终止后进程的退出码 | `void` | `TerminateProcess` 强杀；句柄为空时静默返回 | 声明 `include/winpp/sys/process.hpp:57` · 实现 `include/winpp/detail/process.inl:215` |
| `GetCapturedStdout()` | — | `const std::string&` | 取捕获的 stdout（`spawn` 不捕获，故通常为空） | 声明 `include/winpp/sys/process.hpp:60` · 实现 `include/winpp/detail/process.inl:219` |
| `GetCapturedStderr()` | — | `const std::string&` | 取捕获的 stderr | 声明 `include/winpp/sys/process.hpp:61` · 实现 `include/winpp/detail/process.inl:220` |

---

## 5. 系统工具（`winpp::sys`）

> 示例：[06_sys_registry.cpp](examples/06_sys_registry.cpp)（注册表）、[07_sys_env_time.cpp](examples/07_sys_env_time.cpp)（环境变量与时间）

### 5.1 注册表 `sys::key`

RAII 包装 `HKEY`，析构时 `RegCloseKey`。只可移动。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `key()` | — | 无效对象 | 默认构造，不持有键 | `include/winpp/sys/registry.hpp:20` |
| `key(HKEY h)` | `h`：已打开的键 | — | 接管已有 `HKEY`（`explicit`） | `include/winpp/sys/registry.hpp:21` |
| `key(key&& other)` | `other`：源对象 | — | 移动构造 | 声明 `include/winpp/sys/registry.hpp:23` · 实现 `include/winpp/detail/registry.inl:20` |
| `operator=(key&& other)` | `other`：源对象 | `key&` | 移动赋值 | 声明 `include/winpp/sys/registry.hpp:24` · 实现 `include/winpp/detail/registry.inl:22` |
| `key(const key&)` / `operator=(const key&)` | — | — | 拷贝被 `delete` | `include/winpp/sys/registry.hpp:25`–`:26` |
| `~key()` | — | — | 析构，`RegistryKey` 关闭键 | 声明 `include/winpp/sys/registry.hpp:27` · 实现 `include/winpp/detail/registry.inl:27` |
| `IsValid()` | — | `bool` | 是否持有有效键 | `include/winpp/sys/registry.hpp:29` |
| `GetNative()` | — | `HKEY` | 取原始键句柄 | `include/winpp/sys/registry.hpp:30` |
| `open(HKEY root, StringView subkey, unsigned long access = KEY_READ)` | `root`：根键（如 `HKEY_CURRENT_USER`）；`subkey`：子键路径；`access`：访问权限 | `result<key>` | 打开**已存在**的键（`RegOpenKeyExW`）；失败返回带 `RegOpenKeyExW` 上下文的错误 | 声明 `include/winpp/sys/registry.hpp:33` · 实现 `include/winpp/detail/registry.inl:29` |
| `create(HKEY root, StringView subkey, unsigned long access = KEY_WRITE)` | `root`：根键；`subkey`：子键路径；`access`：访问权限 | `result<key>` | 创建或打开键（`RegCreateKeyExW`，`REG_OPTION_NON_VOLATILE`）；失败返回带 `RegCreateKeyExW` 上下文的错误 | 声明 `include/winpp/sys/registry.hpp:37` · 实现 `include/winpp/detail/registry.inl:39` |
| `GetString(StringView name) const` | `name`：值名 | `result<std::string>` | 读取 `REG_SZ` / `REG_EXPAND_SZ` 字符串值（两次 `RegQueryValueExW`：先查长度再取数据），去尾部 NUL 后转 UTF-8；类型不符时报 `error(0, "值类型不是字符串")`；键无效时报 `ERROR_INVALID_HANDLE`(6) | 声明 `include/winpp/sys/registry.hpp:40` · 实现 `include/winpp/detail/registry.inl:53` |
| `GetDword(StringView name) const` | `name`：值名 | `result<unsigned long>` | 读取 `REG_DWORD` 数值；类型不符时报 `error(0, "值类型不是 DWORD")` | 声明 `include/winpp/sys/registry.hpp:41` · 实现 `include/winpp/detail/registry.inl:79` |
| `SetString(StringView name, StringView value)` | `name`：值名；`value`：UTF-8 文本 | `result<void>` | 写 `REG_SZ` 字符串值（`RegSetValueExW`，包含结尾 NUL） | 声明 `include/winpp/sys/registry.hpp:43` · 实现 `include/winpp/detail/registry.inl:95` |
| `SetDword(StringView name, unsigned long value)` | `name`：值名；`value`：数值 | `result<void>` | 写 `REG_DWORD` 值 | 声明 `include/winpp/sys/registry.hpp:44` · 实现 `include/winpp/detail/registry.inl:109` |
| `RemoveValue(StringView name)` | `name`：值名 | `result<void>` | 删除单个值（`RegDeleteValueW`） | 声明 `include/winpp/sys/registry.hpp:46` · 实现 `include/winpp/detail/registry.inl:122` |
| `RemoveSubkey(StringView subkey)` | `subkey`：子键名 | `result<void>` | 删除子键（`RegDeleteKeyW`，**不递归**，子键非空会失败） | 声明 `include/winpp/sys/registry.hpp:47` · 实现 `include/winpp/detail/registry.inl:132` |
| `RemoveTree(StringView subkey)` | `subkey`：子键名 | `result<void>` | 递归删除子键树（`RegDeleteTreeW`） | 声明 `include/winpp/sys/registry.hpp:48` · 实现 `include/winpp/detail/registry.inl:142` |

> `open` / `create` 现在都带 `WINPP_NODISCARD`（提交 `70006f7` 补齐），忽略返回值会触发编译警告。

### 5.2 环境变量（`env.hpp`）

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `GetEnv(StringView name)` | `name`：变量名 | `result<std::string>` | 读取环境变量为 UTF-8；不存在时返回 `error(203, "GetEnvironmentVariableW")`（`ERROR_ENVVAR_NOT_FOUND`），其他失败用 `CaptureLastError` | 声明 `include/winpp/sys/env.hpp:15` · 实现 `include/winpp/detail/env.inl:18` |
| `SetEnv(StringView name, StringView value)` | `name`：变量名；`value`：变量值 | `result<void>` | 设置当前进程环境变量（`SetEnvironmentVariableW`） | 声明 `include/winpp/sys/env.hpp:16` · 实现 `include/winpp/detail/env.inl:36` |
| `UnsetEnv(StringView name)` | `name`：变量名 | `result<void>` | 删除环境变量（传 `nullptr` 给 `SetEnvironmentVariableW`） | 声明 `include/winpp/sys/env.hpp:17` · 实现 `include/winpp/detail/env.inl:45` |
| `ExpandEnv(StringView input)` | `input`：含 `%VAR%` 的文本 | `std::string` | 用 `ExpandEnvironmentStringsW` 展开 `%VAR%` 引用并转 UTF-8；失败时原样返回输入 | 声明 `include/winpp/sys/env.hpp:20` · 实现 `include/winpp/detail/env.inl:53` |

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
| `FormatTime(const SystemTime& t)` | `t`：时间结构 | `std::string` | 格式化为 `"YYYY-MM-DD HH:MM:SS"`（不含毫秒） | 声明 `include/winpp/sys/time.hpp:30` · 实现 `include/winpp/detail/time.inl:61` |

---

## 6. 界面（`winpp::ui`）

> 示例：[08_ui_window_controls.cpp](examples/08_ui_window_controls.cpp)（窗口/控件/消息框）、[09_ui_dpi_tray_clipboard.cpp](examples/09_ui_dpi_tray_clipboard.cpp)（DPI/托盘/剪贴板）、[12_ui_message_loop.cpp](examples/12_ui_message_loop.cpp)（全局消息循环）

> 界面层的实现全部内联在 `detail/*.inl` 并被对应头文件**无条件包含**，三种分发形态行为一致，不产生导出符号。

### 6.1 `ui::WindowOptions`

| 字段 | 类型 | 默认值 | 含义 | 位置 |
| --- | --- | --- | --- | --- |
| `title` | `StringView` | 空 | 窗口标题（UTF-8） | `include/winpp/ui/window.hpp:32` |
| `width` | `int` | `800` | **客户区**宽度（像素） | `include/winpp/ui/window.hpp:33` |
| `height` | `int` | `600` | **客户区**高度（像素） | `include/winpp/ui/window.hpp:34` |
| `style` | `unsigned long` | `WS_OVERLAPPEDWINDOW` | 窗口样式，原样传给 `CreateWindowExW` | `include/winpp/ui/window.hpp:35` |
| `center` | `bool` | `true` | 是否按屏幕居中；居中时先用 `AdjustWindowRectEx` 把客户区尺寸换算成外框尺寸 | `include/winpp/ui/window.hpp:36` |

### 6.2 `winpp::ui::window`

封装 `HWND` 与按消息号分发的处理器表：`WndProc` 通过 `GWLP_USERDATA` 把消息转回 `this`，未注册的消息一律 `DefWindowProcW`。可移动、不可拷贝。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `handler`（typedef） | — | `std::function<LRESULT(window&, UINT, WPARAM, LPARAM)>` | 消息处理器类型，第一个参数是窗口自身引用，其余与 `WndProc` 同义 | `include/winpp/ui/window.hpp:41` |
| `window()` | — | 空对象 | 默认构造，`m_hWnd = nullptr` | 声明 `include/winpp/ui/window.hpp:43` |
| `window(window&& other)` | `other`：源窗口对象 | — | 移动构造：转移 `HWND` 与处理器表，并把 `GWLP_USERDATA` 重绑到新对象 | 声明 `include/winpp/ui/window.hpp:44` · 实现 `include/winpp/detail/window.inl:15` |
| `operator=(window&& other)` | `other`：源对象 | `window&` | 移动赋值：销毁自身窗口后接管，并重绑 `GWLP_USERDATA` | 声明 `include/winpp/ui/window.hpp:45` · 实现 `include/winpp/detail/window.inl:23` |
| `window(const window&)` / `operator=(const window&)` | — | — | 拷贝被 `delete` | `include/winpp/ui/window.hpp:46`–`:47` |
| `~window()` | — | — | 析构：窗口仍有效时 `DestroyWindow` | 声明 `include/winpp/ui/window.hpp:48` · 实现 `include/winpp/detail/window.inl:36` |
| `create(const WindowOptions& opts)` | `opts`：创建参数 | `result<window>` | 首次调用注册窗口类 `WinppWindowClass`（`CS_HREDRAW \| CS_VREDRAW`、箭头光标、`COLOR_WINDOW` 背景），随后 `CreateWindowExW` 建窗；`center` 为真时按屏幕居中；失败返回 `CaptureLastError("RegisterClassExW")` 或 `CaptureLastError("CreateWindowExW")` | 声明 `include/winpp/ui/window.hpp:50` · 实现 `include/winpp/detail/window.inl:108` |
| `IsValid()` | — | `bool` | `HWND` 非空且 `IsWindow` 为真 | 声明 `include/winpp/ui/window.hpp:52` · 实现 `include/winpp/detail/window.inl:43` |
| `GetNative()` | — | `HWND` | 取原始窗口句柄 | `include/winpp/ui/window.hpp:53` |
| `show(int cmd = SW_SHOW)` | `cmd`：`ShowWindow` 命令 | `void` | 显示窗口，`noexcept` | 声明 `include/winpp/ui/window.hpp:55` · 实现 `include/winpp/detail/window.inl:47` |
| `hide()` | — | `void` | 等价 `show(SW_HIDE)`，`noexcept` | 声明 `include/winpp/ui/window.hpp:56` · 实现 `include/winpp/detail/window.inl:51` |
| `close()` | — | `void` | 投递 `WM_CLOSE`（`PostMessageW`），异步关闭 | 声明 `include/winpp/ui/window.hpp:57` · 实现 `include/winpp/detail/window.inl:55` |
| `SetTitle(StringView title)` | `title`：UTF-8 新标题 | `void` | `SetWindowTextW` 改标题；窗口为空时静默返回 | 声明 `include/winpp/ui/window.hpp:58` · 实现 `include/winpp/detail/window.inl:59` |
| `on(UINT msg, handler h)` | `msg`：消息号；`h`：处理器 | `void` | 注册（或覆盖）某条消息的处理器；处理器签名 `LRESULT(window&, UINT, WPARAM, LPARAM)` | 声明 `include/winpp/ui/window.hpp:61` · 实现 `include/winpp/detail/window.inl:65` |
| `off(UINT msg)` | `msg`：消息号 | `void` | 注销该消息的处理器 | 声明 `include/winpp/ui/window.hpp:62` · 实现 `include/winpp/detail/window.inl:69` |
| `run()` | — | `int` | 局部消息循环：`GetMessageW` → `TranslateMessage` → `DispatchMessageW`，收到 `WM_QUIT` 后返回 `msg.wParam` | 声明 `include/winpp/ui/window.hpp:65` · 实现 `include/winpp/detail/window.inl:73` |
| `wnd_proc(...)`（私有静态） | `hwnd` / `msg` / `wp` / `lp`：标准 WndProc 参数 | `LRESULT CALLBACK` | 静态窗口过程：`WM_NCCREATE` 时把 `this` 写入 `GWLP_USERDATA` 并记录 `HWND`，之后转给 `dispatch`；找不到对象时走 `DefWindowProcW` | 声明 `include/winpp/ui/window.hpp:68` · 实现 `include/winpp/detail/window.inl:82` |
| `dispatch(UINT msg, WPARAM wp, LPARAM lp)`（私有） | 同消息参数 | `LRESULT` | 查处理器表：命中则调用；未命中且为 `WM_DESTROY` 时 `PostQuitMessage(0)`；最后 `DefWindowProcW` | 声明 `include/winpp/ui/window.hpp:69` · 实现 `include/winpp/detail/window.inl:97` |

> 注意：默认 `WM_DESTROY` 会投递退出消息，因此不注册 `WM_DESTROY` 处理器也能让 `run()` 正常返回；若自己处理 `WM_CLOSE`，记得 `DestroyWindow`。

### 6.3 `ui::MessageLoop`

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `MessageLoop()` | — | `int` | 不绑定具体窗口的全局消息循环，逻辑与 `window::run()` 相同，返回 `WM_QUIT` 的 `wParam` | 声明 `include/winpp/ui/window.hpp:76` · 实现 `include/winpp/detail/window.inl:164` |

### 6.4 `winpp::ui::control` 及控件子类

`control` 是所有控件的薄壳基类：只管创建、文本、启停、显隐，不含布局引擎。析构时销毁窗口。可移动、不可拷贝。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `control()` | — | 空对象 | 默认构造，`m_hWnd = nullptr` | 声明 `include/winpp/ui/controls.hpp:28` |
| `control(control&& other)` | `other`：源对象 | — | 移动构造，转移 `HWND` | 声明 `include/winpp/ui/controls.hpp:29` · 实现 `include/winpp/detail/controls.inl:7` |
| `operator=(control&& other)` | `other`：源对象 | `control&` | 移动赋值，先销毁自身控件 | 声明 `include/winpp/ui/controls.hpp:30` · 实现 `include/winpp/detail/controls.inl:11` |
| `control(const control&)` / `operator=(const control&)` | — | — | 拷贝被 `delete` | `include/winpp/ui/controls.hpp:31`–`:32` |
| `~control()` | — | — | 析构，调用 `destroy()` | 声明 `include/winpp/ui/controls.hpp:33` · 实现 `include/winpp/detail/controls.inl:20` |
| `IsValid()` | — | `bool` | `HWND` 非空且 `IsWindow` 为真 | 声明 `include/winpp/ui/controls.hpp:35` · 实现 `include/winpp/detail/controls.inl:31` |
| `GetNative()` | — | `HWND` | 取原始控件句柄 | `include/winpp/ui/controls.hpp:36` |
| `SetText(StringView GetText)` | `GetText`：UTF-8 文本（参数名按源码如实记录） | `void` | `SetWindowTextW` 设置控件文本 | 声明 `include/winpp/ui/controls.hpp:38` · 实现 `include/winpp/detail/controls.inl:35` |
| `GetText()` | — | `std::string` | 读取控件文本并转 UTF-8；句柄为空或文本为空时返回空串 | 声明 `include/winpp/ui/controls.hpp:39` · 实现 `include/winpp/detail/controls.inl:41` |
| `SetEnabled(bool on)` | `on`：是否启用 | `void` | `EnableWindow` 启用/禁用控件 | 声明 `include/winpp/ui/controls.hpp:40` · 实现 `include/winpp/detail/controls.inl:53` |
| `show(int cmd = SW_SHOW)` | `cmd`：`ShowWindow` 命令 | `void` | 显示控件 | 声明 `include/winpp/ui/controls.hpp:41` · 实现 `include/winpp/detail/controls.inl:57` |
| `hide()` | — | `void` | 隐藏控件（`SW_HIDE`），`noexcept` | 声明 `include/winpp/ui/controls.hpp:42` · 实现 `include/winpp/detail/controls.inl:61` |
| `destroy()`（protected） | — | `void` | 若窗口仍存在则 `DestroyWindow` 并置空，`noexcept` | 声明 `include/winpp/ui/controls.hpp:45` · 实现 `include/winpp/detail/controls.inl:24` |

#### `button`

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `button::create(HWND parent, StringView GetText, int id, int x, int y, int w, int h)` | `parent`：父窗口；`GetText`：按钮文字；`id`：控件 ID（`WM_COMMAND` 里用）；`x`/`y`/`w`/`h`：位置与尺寸 | `result<button>` | 创建 `BUTTON` 类控件，样式 `WS_CHILD \| WS_VISIBLE \| BS_PUSHBUTTON`；失败返回 `CaptureLastError("CreateWindowExW(button)")` | 声明 `include/winpp/ui/controls.hpp:51` · 实现 `include/winpp/detail/controls.inl:65` |

#### `edit`

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `edit::create(HWND parent, StringView GetText, int id, int x, int y, int w, int h)` | `parent`：父窗口；`GetText`：初始文本；`id`：控件 ID；`x`/`y`/`w`/`h`：位置与尺寸 | `result<edit>` | 创建单行输入框：`EDIT` 类 + `WS_EX_CLIENTEDGE`、`ES_LEFT \| ES_AUTOHSCROLL`；失败返回 `CaptureLastError("CreateWindowExW(edit)")` | 声明 `include/winpp/ui/controls.hpp:57` · 实现 `include/winpp/detail/controls.inl:81` |

#### `ListBox`

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `ListBox::create(HWND parent, int id, int x, int y, int w, int h)` | `parent`：父窗口；`id`：控件 ID；`x`/`y`/`w`/`h`：位置与尺寸 | `result<ListBox>` | 创建列表框：`LISTBOX` 类 + `WS_EX_CLIENTEDGE`、`WS_VSCROLL \| LBS_NOTIFY`；失败返回 `CaptureLastError("CreateWindowExW(ListBox)")` | 声明 `include/winpp/ui/controls.hpp:63` · 实现 `include/winpp/detail/controls.inl:97` |
| `AddItem(StringView GetText)` | `GetText`：条目文本 | `void` | `LB_ADDSTRING` 追加一项；句柄为空时静默返回 | 声明 `include/winpp/ui/controls.hpp:65` · 实现 `include/winpp/detail/controls.inl:111` |
| `GetCount()` | — | `int` | `LB_GETCOUNT` 取条目数；句柄为空返回 0 | 声明 `include/winpp/ui/controls.hpp:66` · 实现 `include/winpp/detail/controls.inl:117` |
| `GetItem(int index)` | `index`：条目下标（0 起） | `std::string` | 取指定条目文本并转 UTF-8；越界或失败返回空串 | 声明 `include/winpp/ui/controls.hpp:67` · 实现 `include/winpp/detail/controls.inl:122` |
| `GetSelection()` | — | `int` | 当前选中项下标（`LB_GETCURSEL`），无选中或句柄为空返回 -1 | 声明 `include/winpp/ui/controls.hpp:68` · 实现 `include/winpp/detail/controls.inl:135` |
| `SetSelection(int index)` | `index`：要选中的下标 | `void` | `LB_SETCURSEL` 设置选中项（不发通知消息） | 声明 `include/winpp/ui/controls.hpp:69` · 实现 `include/winpp/detail/controls.inl:140` |

### 6.5 `ui::ShowMessageBox`

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `ShowMessageBox(HWND owner, StringView GetText, StringView caption, unsigned int type = MB_OK \| MB_ICONINFORMATION)` | `owner`：所有者窗口（可为 `nullptr`）；`GetText`：正文；`caption`：标题；`type`：`MB_*` 组合 | `int` | 弹模态消息框（`MessageBoxW`），返回值语义与 Win32 一致（`IDOK` / `IDCANCEL` / `IDYES` 等） | `include/winpp/ui/dialog.hpp:20` |

### 6.6 DPI（`dpi.hpp`）

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `EnableDpiAwareness()` | — | `void` | 开启进程级 DPI 感知：优先动态加载并调用 `SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2)`，失败则降级为 `SetProcessDPIAware()`；老系统上两者都不可用则静默忽略 | 声明 `include/winpp/ui/dpi.hpp:20` · 实现 `include/winpp/detail/dpi.inl:14` |
| `GetWindowDpi(HWND hwnd)` | `hwnd`：目标窗口 | `unsigned int` | 取窗口 DPI：优先动态加载的 `GetDpiForWindow`；失败回退 `GetDC` + `GetDeviceCaps(LOGPIXELSX)`；仍失败返回 96 | 声明 `include/winpp/ui/dpi.hpp:23` · 实现 `include/winpp/detail/dpi.inl:37` |

### 6.7 `ui::TrayIcon`

托盘图标：构造不注册，`add` 才出现，析构自动移除。不可拷贝。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `TrayIcon()` | — | 未添加状态 | 构造并清零 `NOTIFYICONDATAW`，`m_bAdded = false` | 声明 `include/winpp/ui/tray.hpp:24` · 实现 `include/winpp/detail/tray.inl:7` |
| `~TrayIcon()` | — | — | 析构自动 `remove()` | 声明 `include/winpp/ui/tray.hpp:25` · 实现 `include/winpp/detail/tray.inl:12` |
| `TrayIcon(const TrayIcon&)` / `operator=` | — | — | 拷贝被 `delete` | `include/winpp/ui/tray.hpp:27`–`:28` |
| `add(HWND owner, unsigned int id, StringView tooltip, HICON icon = nullptr)` | `owner`：接收回调消息的窗口；`id`：图标 ID；`tooltip`：提示文字（最多 127 字符，超长截断）；`icon`：图标句柄，`nullptr` 时用系统默认应用图标 | `result<void>` | `Shell_NotifyIconW(NIM_ADD)` 添加托盘图标，回调消息固定为 `WM_APP + 1`；已添加时会先移除旧的；失败返回 `CaptureLastError("Shell_NotifyIconW(NIM_ADD)")`（方法名按源码仍为小写 `add`） | 声明 `include/winpp/ui/tray.hpp:31` · 实现 `include/winpp/detail/tray.inl:16` |
| `remove()` | — | `void` | `Shell_NotifyIconW(NIM_DELETE)` 移除图标；未添加时无操作 | 声明 `include/winpp/ui/tray.hpp:33` · 实现 `include/winpp/detail/tray.inl:37` |
| `SetTooltip(StringView tooltip)` | `tooltip`：新提示文字 | `void` | `NIM_MODIFY` 更新提示文字；未添加时无操作 | 声明 `include/winpp/ui/tray.hpp:34` · 实现 `include/winpp/detail/tray.inl:43` |
| `IsAdded()` | — | `bool` | 当前是否已添加 | `include/winpp/ui/tray.hpp:36` |

### 6.8 剪贴板（`clipboard.hpp`）

| 函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `GetClipboardText()` | — | `result<std::string>` | 读取剪贴板 `CF_UNICODETEXT` 并转 UTF-8；打开失败返回 `CaptureLastError("OpenClipboard")`，没有文本时返回 `error(0, "剪贴板中没有文本")` | 声明 `include/winpp/ui/clipboard.hpp:15` · 实现 `include/winpp/detail/clipboard.inl:19` |
| `SetClipboardText(StringView GetText)` | `GetText`：要写入的 UTF-8 文本 | `result<void>` | 清空剪贴板并写入 `CF_UNICODETEXT`（`GlobalAlloc` → 拷贝 → `SetClipboardData`）；成功后内存归系统所有，失败时释放内存并返回 `CaptureLastError` | 声明 `include/winpp/ui/clipboard.hpp:16` · 实现 `include/winpp/detail/clipboard.inl:40` |

---

## 7. GDI 绘制（`winpp::gdi`）

> 示例：[10_gdi_draw.cpp](examples/10_gdi_draw.cpp)

### 7.1 `winpp::gdi::DeviceContext`

设备上下文包装：区分「借用」与「拥有」——只有拥有者析构时才释放，借来的（如 `BeginPaint` 的 DC）不释放。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `DeviceContext()` | — | 空对象 | 默认构造，不持有 DC | `include/winpp/gdi/dc.hpp:26` |
| `DeviceContext(HDC h)` | `h`：外部 DC | — | 以**借用**语义构造（`m_bOwns = false`，析构不释放） | `include/winpp/gdi/dc.hpp:27` |
| `DeviceContext(DeviceContext&& other)` | `other`：源对象 | — | 移动构造，转移所有权 | 声明 `include/winpp/gdi/dc.hpp:29` · 实现 `include/winpp/detail/gdi.inl:20` |
| `operator=(DeviceContext&& other)` | `other`：源对象 | `DeviceContext&` | 移动赋值，先释放自身 | 声明 `include/winpp/gdi/dc.hpp:30` · 实现 `include/winpp/detail/gdi.inl:27` |
| `DeviceContext(const DeviceContext&)` / `operator=` | — | — | 拷贝被 `delete` | `include/winpp/gdi/dc.hpp:31`–`:32` |
| `~DeviceContext()` | — | — | 析构调用 `release()` | 声明 `include/winpp/gdi/dc.hpp:33` · 实现 `include/winpp/detail/gdi.inl:40` |
| `IsValid()` | — | `bool` | DC 是否非空 | `include/winpp/gdi/dc.hpp:35` |
| `GetNative()` | — | `HDC` | 取原始 DC 句柄 | `include/winpp/gdi/dc.hpp:36` |
| `borrow(HDC h)` | `h`：外部 DC | `DeviceContext` | 借用外部 DC（如 `BeginPaint` 返回值），析构**不**释放，`noexcept` | 声明 `include/winpp/gdi/dc.hpp:39` · 实现 `include/winpp/detail/gdi.inl:58` |
| `FromWindow(HWND hwnd)` | `hwnd`：窗口句柄；传 `nullptr` 表示屏幕 DC | `result<DeviceContext>` | `GetDC` 取窗口 DC，析构时 `ReleaseDC`；失败返回 `CaptureLastError("GetDC")` | 声明 `include/winpp/gdi/dc.hpp:42` · 实现 `include/winpp/detail/gdi.inl:65` |
| `CreateCompatible(HDC src)` | `src`：参照 DC（可为 `nullptr`，按屏幕 DC 创建） | `result<DeviceContext>` | `CreateCompatibleDC` 建内存 DC，析构时 `DeleteDC`；失败返回 `CaptureLastError("CreateCompatibleDC")` | 声明 `include/winpp/gdi/dc.hpp:45` · 实现 `include/winpp/detail/gdi.inl:76` |
| `release()` | — | `void` | 立即释放：拥有者按来源 `ReleaseDC` / `DeleteDC`，借用的只置空；`noexcept` | 声明 `include/winpp/gdi/dc.hpp:47` · 实现 `include/winpp/detail/gdi.inl:44` |
| `FillRect(const RECT& rc, HBRUSH brush)` | `rc`：矩形；`brush`：画刷 | `void` | `FillRect` 填充矩形，`noexcept` | 声明 `include/winpp/gdi/dc.hpp:50` · 实现 `include/winpp/detail/gdi.inl:86` |
| `TextOut(int x, int y, StringView GetText)` | `x`/`y`：左上角坐标；`GetText`：UTF-8 文本 | `void` | `TextOutW` 在指定位置画文本 | 声明 `include/winpp/gdi/dc.hpp:51` · 实现 `include/winpp/detail/gdi.inl:90` |
| `TextRect(const RECT& rc, StringView GetText, unsigned format = DT_LEFT)` | `rc`：布局矩形；`GetText`：文本；`format`：`DT_*` 格式标志 | `void` | `DrawTextW` 在矩形内排版（内部复制一份 `RECT`，不改调用方数据） | 声明 `include/winpp/gdi/dc.hpp:52` · 实现 `include/winpp/detail/gdi.inl:96` |
| `SetTextColor(COLORREF color)` | `color`：`RGB(r,g,b)` | `void` | 设置文字颜色（`SetTextColor`），`noexcept` | 声明 `include/winpp/gdi/dc.hpp:53` · 实现 `include/winpp/detail/gdi.inl:103` |
| `SetBkMode(int mode)` | `mode`：`TRANSPARENT` / `OPAQUE` | `void` | 设置背景模式（`SetBkMode`），`noexcept` | 声明 `include/winpp/gdi/dc.hpp:54` · 实现 `include/winpp/detail/gdi.inl:107` |
| `SetBkColor(COLORREF color)` | `color`：背景色 | `void` | 设置背景色（`SetBkColor`），`noexcept` | 声明 `include/winpp/gdi/dc.hpp:55` · 实现 `include/winpp/detail/gdi.inl:111` |
| `DrawRectangle(const RECT& rc)` | `rc`：矩形 | `void` | 用当前画笔画矩形外框（`rectangle`），`noexcept` | 声明 `include/winpp/gdi/dc.hpp:56` · 实现 `include/winpp/detail/gdi.inl:115` |
| `DrawLine(int x1, int y1, int x2, int y2)` | 起点 `x1,y1`；终点 `x2,y2` | `void` | `MoveToEx` + `LineTo` 用当前画笔画线段，`noexcept` | 声明 `include/winpp/gdi/dc.hpp:57` · 实现 `include/winpp/detail/gdi.inl:119` |
| `DrawEllipse(const RECT& rc)` | `rc`：外接矩形 | `void` | 用当前画笔/画刷画椭圆（`ellipse`），`noexcept` | 声明 `include/winpp/gdi/dc.hpp:58` · 实现 `include/winpp/detail/gdi.inl:125` |

### 7.2 `winpp::gdi::BackBuffer`（双缓冲）

先画到兼容位图，再 `flush()` 一次性贴回目标 DC，避免闪烁。

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `BackBuffer()` | — | 空对象 | 默认构造，全部句柄置空 | 声明 `include/winpp/gdi/dc.hpp:69` · 实现 `include/winpp/detail/gdi.inl:132` |
| `BackBuffer(BackBuffer&& other)` | `other`：源对象 | — | 移动构造，转移 DC / 位图 / 目标 DC 与尺寸 | 声明 `include/winpp/gdi/dc.hpp:70` · 实现 `include/winpp/detail/gdi.inl:136` |
| `operator=(BackBuffer&& other)` | `other`：源对象 | `BackBuffer&` | 移动赋值，先 `destroy()` 自身 | 声明 `include/winpp/gdi/dc.hpp:71` · 实现 `include/winpp/detail/gdi.inl:147` |
| `BackBuffer(const BackBuffer&)` / `operator=` | — | — | 拷贝被 `delete` | `include/winpp/gdi/dc.hpp:72`–`:73` |
| `~BackBuffer()` | — | — | 析构调用 `destroy()` | 声明 `include/winpp/gdi/dc.hpp:74` · 实现 `include/winpp/detail/gdi.inl:166` |
| `create(HDC target, int width, int height)` | `target`：目标 DC；`width`/`height`：缓冲尺寸（必须 > 0） | `result<BackBuffer>` | `CreateCompatibleDC` + `CreateCompatibleBitmap` + `SelectObject` 建立双缓冲；参数非法返回 `error(87, "BackBuffer::create")`（`ERROR_INVALID_PARAMETER`），建位图失败时顺手删除内存 DC 并返回 `CaptureLastError` | 声明 `include/winpp/gdi/dc.hpp:76` · 实现 `include/winpp/detail/gdi.inl:184` |
| `IsValid()` | — | `bool` | 内存 DC 是否有效 | `include/winpp/gdi/dc.hpp:78` |
| `GetNative()` | — | `HDC` | 取内存 DC，供 `gdi::DeviceContext` 包装后绘制 | `include/winpp/gdi/dc.hpp:79` |
| `flush(int x = 0, int y = 0)` | `x`/`y`：贴到目标 DC 的左上角坐标 | `void` | `BitBlt(SRCCOPY)` 把整块缓冲贴回目标 DC；任一 DC 为空时静默返回，`noexcept` | 声明 `include/winpp/gdi/dc.hpp:81` · 实现 `include/winpp/detail/gdi.inl:210` |
| `destroy()`（私有） | — | `void` | 恢复原选入位图、删除内存 DC 与位图，所有字段清零，`noexcept` | 声明 `include/winpp/gdi/dc.hpp:84` · 实现 `include/winpp/detail/gdi.inl:170` |

### 7.3 GDI 对象与工厂（`objects.hpp`）

`pen` / `brush` / `font` 是 `BasicHandle` 的别名，析构自动 `DeleteObject`。

| 别名/函数 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `pen` | — | 类型别名 | `winpp::PenHandle`（`BasicHandle<PenTraits>`） | `include/winpp/gdi/objects.hpp:22` |
| `brush` | — | 类型别名 | `winpp::BrushHandle`（`BasicHandle<BrushTraits>`） | `include/winpp/gdi/objects.hpp:23` |
| `font` | — | 类型别名 | `winpp::FontHandle`（`BasicHandle<FontTraits>`） | `include/winpp/gdi/objects.hpp:24` |
| `MakePen(COLORREF color, int width = 1, int style = PS_SOLID)` | `color`：颜色；`width`：线宽；`style`：`PS_*` 笔样式 | `result<pen>` | `CreatePen` 创建画笔；失败返回 `CaptureLastError("CreatePen")` | `include/winpp/gdi/objects.hpp:26` · 实现 `include/winpp/detail/gdi.inl:218` |
| `MakeSolidBrush(COLORREF color)` | `color`：颜色 | `result<brush>` | `CreateSolidBrush` 创建实心画刷；失败返回 `CaptureLastError("CreateSolidBrush")` | `include/winpp/gdi/objects.hpp:27` · 实现 `include/winpp/detail/gdi.inl:224` |
| `MakeFont(StringView face, int height, int weight = FW_NORMAL)` | `face`：字体名（UTF-8）；`height`：逻辑高度；`weight`：字重 | `result<font>` | `CreateFontW` 创建字体（`DEFAULT_CHARSET`、`CLEARTYPE_QUALITY`）；失败返回 `CaptureLastError("CreateFontW")` | `include/winpp/gdi/objects.hpp:28` · 实现 `include/winpp/detail/gdi.inl:230` |

#### `ObjectSelector`

| 成员 | 参数 | 返回 | 作用 | 位置 |
| --- | --- | --- | --- | --- |
| `ObjectSelector(HDC hdc, HGDIOBJ obj)` | `hdc`：目标 DC；`obj`：要选入的对象 | — | 构造时 `SelectObject` 把对象选进 DC，并记录原对象；`hdc` 为空时什么也不做 | `include/winpp/gdi/objects.hpp:34` |
| `~ObjectSelector()` | — | — | 析构时恢复原对象（`SelectObject(hdc_, old_)`） | `include/winpp/gdi/objects.hpp:38` |
| `ObjectSelector(const ObjectSelector&)` / `operator=` | — | — | 拷贝被 `delete` | `include/winpp/gdi/objects.hpp:42`–`:43` |
| `GetOld()` | — | `HGDIOBJ` | 返回被替换下来的原对象 | `include/winpp/gdi/objects.hpp:45` |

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

## 9. 错误码与错误上下文速查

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

## 10. 使用注意

1. **`result` 成功/失败判定必须显式做**：失败时 `value()` 会 `std::terminate()`，不是抛异常。
2. **参数默认值里的宏依赖 `windows.h`**：`MakePen` / `MakeFont` / `ShowMessageBox` 的默认实参用了 `PS_SOLID` / `FW_NORMAL` / `MB_*`，包含对应头文件时 Windows 头已被引入，无需额外处理。
3. **`join` 不处理 `..` 与重复分隔符**，需要规范化请配合 `fs::GetFullPath`。
4. **`sys::run` 的输出是原始字节**，代码页转换由调用方负责。
5. **`process::spawn` 的 `capture_*` 被忽略**，需要捕获输出请用 `sys::run`。
6. **`window` / `control` / `DeviceContext` / `TrayIcon` 均不可拷贝**，需要转移时用 `std::move`。
7. **`DeviceContext(HDC)` 与 `DeviceContext::borrow` 是借用语义**：DC 的生命周期由调用方管理（如 `EndPaint` 之后不要再使用）。
8. **`BackBuffer::GetNative()` 返回内存 DC**，绘制前需用 `gdi::DeviceContext::borrow` 包一层（或直接调用 Win32 函数）。
9. **`MessageLoop()` / `window::run()` 需要当前线程是 GUI 线程**，且 `WM_QUIT` 之前的消息都会被 `TranslateMessage` 处理。
10. **`com::initialize()` 是进程内 STA 初始化**：每个线程各调用一次、配对 `uninitialize()`。
11. **命名规范是逐步落地的**：`fs::access`、若干结构体字段、`error::message()`、`result::map`、`TrayIcon::add` 等仍保留旧写法，迁移时以本文「位置」列的实际源码为准。

---

## 11. 函数索引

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
