# WinAPI++ API 参考

> 版本：v1.0.0 · 对应设计文档：Plan0 v1.1 · 最后更新：2026-12-24（统一 Handle 架构 + 服务 API + 自有 String + 评审修复）
>
> 本文档只描述**已实现并通过测试**的接口。规划中的接口见 Plan0 §11 里程碑。
>
> **统一 Handle**：所有长生命周期资源通过 `winpp::handle`（`HandleID` + `kind`）标识并用内部句柄表管理（RAII、引用计数、复用池、类型核对）；业务操作由各命名空间自由函数完成。
>
> 需要逐函数的参数、返回值、作用与源码位置时，见 [docs/API.md](docs/API.md)（逐函数参考）。
>
> **单文件版**：根目录 `WinAPIplus.h` 为完整功能单文件（header-only），`#include "WinAPIplus.h"` 即可使用，不依赖项目本体。

---

## 0. 快速索引

| 头文件 | 内容 | 里程碑 |
| --- | --- | --- |
| `<winpp/winpp.hpp>` | 总入口，包含以下全部 | — |
| `<winpp/compat/config.hpp>` | 标准检测宏 | M0 |
| `<winpp/compat/export.hpp>` | `WINPP_API` / `WINPP_INLINE` | M0 |
| `<winpp/compat/shims.hpp>` | `StringView` / `span` / `WINPP_NODISCARD` | M0 |
| `<winpp/core/error.hpp>` | `winpp::error`、`FormatWin32Message`、`CaptureLastError` | M0 |
| `<winpp/core/result.hpp>` | `result<T>`、`Ok()`、`fail()` | M0/M1 |
| `<winpp/core/check.hpp>` | `WINPP_TRY` / `WINPP_TRY_VOID` | M1 |
| `<winpp/core/handle.hpp>` | `BasicHandle<Traits>` | M0 |
| `<winpp/core/traits.hpp>` | 句柄 traits 与别名 | M0 |
| `<winpp/core/string.hpp>` | `ToUtf8` / `ToWide` / `WideString` | M0 |
| `<winpp/fs/file.hpp>` | `fs::file`、`fs::open` | M2 |
| `<winpp/fs/path.hpp>` | 路径工具 | M2 |
| `<winpp/sys/process.hpp>` | `sys::run`、`sys::process` | M3 |
| `<winpp/ui/window.hpp>` | `ui::window`、`ui::MessageLoop` | M4 |
| `<winpp/ui/dpi.hpp>` | DPI 感知 | M4 |
| `<winpp/ui/controls.hpp>` | `button` / `edit` / `ListBox` | M5 |
| `<winpp/ui/dialog.hpp>` | `ShowMessageBox` | M5 |
| `<winpp/ui/tray.hpp>` | `TrayIcon` | M5 |
| `<winpp/sys/registry.hpp>` | `sys::key`（注册表） | M6 |
| `<winpp/sys/env.hpp>` | 环境变量 | M6 |
| `<winpp/sys/time.hpp>` | 时间 | M6 |
| `<winpp/ui/clipboard.hpp>` | 剪贴板 | M6 |
| `<winpp/com/com_ptr.hpp>` | `com::ComPtr` | M6 |
| `<winpp/gdi/dc.hpp>` | `gdi::DeviceContext`、`BackBuffer` | M7 |
| `<winpp/gdi/objects.hpp>` | `pen` / `brush` / `font`、`ObjectSelector` | M7 |

---

## 1. 使用约定

### 1.1 头文件

```cpp
#include <winpp/winpp.hpp>   // 一般只用这一个
```

需要控制编译开销时，也可以只包含具体子头，例如 `<winpp/fs/file.hpp>`。

### 1.2 命名空间

| 命名空间 | 用途 |
| --- | --- |
| `winpp` | 核心类型（`error`、`result`、句柄、字符串） |
| `winpp::fs` | 文件与路径 |
| `winpp::sys` | 进程、管道 |

### 1.3 错误处理约定

**所有可能失败的操作都返回 `result<T>`，不抛异常。**

```cpp
auto r = winpp::fs::open("a.txt", winpp::fs::access::read);
if (!r) {
    // r.error() 是 winpp::error
    std::printf("%s\n", r.error().message().c_str());
    return;
}
auto& f = r.value();
```

- `result<T>` 转换到 `bool` 判断成败。
- `error::message()` 是**延迟格式化**：只有真正调用时才调 `FormatMessageW`。
- 失败时调用 `value()` 会 `std::terminate()`，调试期能立刻定位。

### 1.4 字符串与编码

| 规则 | 说明 |
| --- | --- |
| 入参 | 一律 `winpp::StringView`（UTF-8） |
| 返回 | 一律 `winpp::String`（UTF-8，内部 UTF-8 存储，SSO + 移动语义） |
| 与 Win32 交界 | 内部统一转 UTF-16，调用方不需要看见 `wchar_t` |
| 源文件编码 | UTF-8 无 BOM；MSVC 需 `/utf-8`（CMake 已自动加） |

### 1.5 标准与编译器支持

| 编译器 | 标准 | 说明 |
| --- | --- | --- |
| MSVC（VS2022+） | 仅 C++17 | `/std:c++17` |
| MinGW-w64 GCC | C++11 / C++17 / C++23 | 要求 GCC ≥ 11、UCRT、posix 线程模型 |

公共 API 在三个标准下**签名逐字相同**；C++11 下由 `winpp::` 垫片提供 `StringView` 等。

---

## 2. 宏与配置

### 2.1 导出与内联

| 宏 | 含义 | 定义条件 |
| --- | --- | --- |
| `WINPP_API` | 符号导出/导入 | header-only 为空；静态库为空；DLL 下为 `dllexport`/`dllimport` |
| `WINPP_INLINE` | 实现片段内联 | header-only 为 `inline`；库模式为空 |

用户一般不需要直接使用这两个宏，除非自己写实现片段。

### 2.2 标准检测（`config.hpp`）

| 宏 | 含义 |
| --- | --- |
| `WINPP_CPLUSPLUS` | 实际标准版本号（MSVC 优先读 `_MSVC_LANG`） |
| `WINPP_CXX_STD` | 归一化后的 `11` / `17` / `23` |
| `WINPP_HAS_STRING_VIEW` | 是否有 `std::string_view` |
| `WINPP_HAS_SPAN` | 是否有 `std::span`（C++20+） |
| `WINPP_HAS_EXPECTED` | 是否有 `std::expected`（C++23） |
| `WINPP_HAS_NODISCARD` | 是否支持 `[[nodiscard]]` |
| `WINPP_HAS_IF_CONSTEXPR` | 是否支持 `if constexpr` |
| `WINPP_HAS_STRUCTURED_BIND` | 是否支持结构化绑定 |

### 2.3 属性宏

```cpp
#define WINPP_NODISCARD   // C++17+ 为 [[nodiscard]]；GCC 为 __attribute__((warn_unused_result))
```

### 2.4 错误传播宏（`check.hpp`）

#### `WINPP_TRY(var, expr)`

执行 `expr`（必须返回 `result<T>`）：
- 失败 → 把 `error` 直接返回给调用者；
- 成功 → 把值移动构造到 `var`。

```cpp
winpp::result<int> quarter(int v) {
    WINPP_TRY(h, halve(v));      // h 是 int
    WINPP_TRY(q, halve(h));
    return winpp::Ok(q);
}
```

#### `WINPP_TRY_VOID(expr)`

用于 `result<void>`，只做失败短路，不绑定变量：

```cpp
winpp::result<int> checked_double(int v) {
    WINPP_TRY_VOID(require_positive(v));
    return winpp::Ok(v * 2);
}
```

---

## 3. 核心类型

### 3.1 `winpp::error`

```cpp
struct error {
    unsigned long   code = 0;    // Win32 错误码（0 表示无 Win32 来源）
    std::error_code sys;         // 可选的 std::error_code
    StringView     context;     // 出错位置，如 "CreateFileW"

    error();
    error(unsigned long c, StringView ctx = StringView());
    explicit error(std::error_code ec, StringView ctx = StringView());

    WINPP_NODISCARD winpp::String message() const;
    explicit operator bool() const noexcept;
};
```

| 成员 | 说明 |
| --- | --- |
| `code` | Win32 错误码（`GetLastError()` 的返回值） |
| `sys` | 标准库错误码，适用于 `std::filesystem` 等场景 |
| `context` | 出错位置标签，便于日志定位 |
| `message()` | 格式化为 UTF-8 文本；延迟调用 `FormatMessageW` |
| `operator bool` | `code != 0` 或 `sys` 非零时为真 |

```cpp
winpp::error e(2, "CreateFileW");
std::printf("%s\n", e.message().c_str());   // 系统找不到指定的文件。
```

#### 自由函数

```cpp
WINPP_NODISCARD WINPP_API winpp::String FormatWin32Message(unsigned long code);
WINPP_NODISCARD WINPP_API error CaptureLastError(StringView context = StringView()) noexcept;
```

- `FormatWin32Message(code)`：把 Win32 错误码格式化成 UTF-8。
- `CaptureLastError(ctx)`：捕获当前线程的 `GetLastError()`。

#### 错误码判定

```cpp
bool IsNotFound(const error& e) noexcept;      // code == 2   (ERROR_FILE_NOT_FOUND)
bool IsAccessDenied(const error& e) noexcept;  // code == 5   (ERROR_ACCESS_DENIED)
bool IsAlreadyExists(const error& e) noexcept; // code == 183 (ERROR_ALREADY_EXISTS)
```

### 3.2 `winpp::result<T>`

```cpp
template <class T>
class result {
public:
    result(const T& v);
    result(T&& v);
    result(winpp::error e);

    result(const result&);
    result(result&&) noexcept;
    result& operator=(const result&);
    result& operator=(result&&) noexcept;

    bool HasValue() const noexcept;
    explicit operator bool() const noexcept;

    T&       value() &;
    const T& value() const &;
    T&&      value() &&;

    const winpp::error& error() const noexcept;
    template <class U> T ValueOr(U&& fallback) const;

    template <class F> auto map(F&& f) const -> result<U>;
    template <class F> auto AndThen(F&& f) const -> R;
};
```

| 方法 | 说明 |
| --- | --- |
| `HasValue()` / `operator bool` | 是否成功 |
| `value()` | 取值的三种重载；失败时 `terminate` |
| `error()` | 取错误；仅在失败时有效 |
| `ValueOr(fallback)` | 失败时返回回退值 |
| `map(f)` | 成功时把值交给 `f` 变换，失败原样传递 |
| `AndThen(f)` | 成功时调用返回 `result<U>` 的 `f`，失败短路 |

```cpp
auto r = winpp::Ok(21).map([](int v) { return std::to_string(v * 2); });
// r.value() == "42"

auto q = winpp::Ok(10).AndThen([](int v) -> winpp::result<int> {
    return winpp::Ok(v + 1);
});
// q.value() == 11
```

#### `result<void>`

```cpp
template <> class result<void> {
public:
    result();
    result(winpp::error e);

    bool HasValue() const noexcept;
    explicit operator bool() const noexcept;
    void value() const;
    const winpp::error& error() const noexcept;

    template <class F> auto AndThen(F&& f) const -> R;
};
```

#### 工厂

```cpp
template <class T> result<typename std::decay<T>::type> Ok(T&& v);
inline result<void> fail(winpp::error e);
```

```cpp
auto a = winpp::Ok(7);                  // result<int>
auto b = winpp::fail(winpp::error(1));  // result<void>
```

### 3.3 `winpp::BasicHandle<Traits>`

```cpp
template <class Traits>
class BasicHandle {
public:
    typedef typename Traits::value_type value_type;

    BasicHandle() noexcept;
    explicit BasicHandle(value_type h) noexcept;

    BasicHandle(BasicHandle&&) noexcept;
    BasicHandle& operator=(BasicHandle&&) noexcept;
    BasicHandle(const BasicHandle&) = delete;
    BasicHandle& operator=(const BasicHandle&) = delete;
    ~BasicHandle();

    bool       IsValid() const noexcept;
    value_type get() const noexcept;      // 逃生通道：取原始句柄
    value_type release() noexcept;        // 放弃所有权
    void       reset(value_type h = Traits::invalid()) noexcept;
    explicit   operator bool() const noexcept;
};
```

- 默认构造为「无效」状态。
- 移动后源对象自动置为无效。
- 析构时调用 `Traits::close()`。

### 3.4 句柄 traits（`traits.hpp`）

| traits | 句柄类型 | 无效值 | 关闭方式 |
| --- | --- | --- | --- |
| `file_traits` | `HANDLE` | `INVALID_HANDLE_VALUE` | `CloseHandle` |
| `event_traits` | `HANDLE` | `nullptr` | `CloseHandle` |
| `mutex_traits` | `HANDLE` | `nullptr` | `CloseHandle` |
| `semaphore_traits` | `HANDLE` | `nullptr` | `CloseHandle` |
| `module_traits` | `HMODULE` | `nullptr` | `FreeLibrary` |

对应别名：

```cpp
typedef BasicHandle<file_traits>      FileHandle;
typedef BasicHandle<event_traits>     EventHandle;
typedef BasicHandle<mutex_traits>     mutex_handle;
typedef BasicHandle<semaphore_traits> semaphore_handle;
typedef BasicHandle<module_traits>    module_handle;
```

### 3.5 字符串：`winpp::String` 与转换（`string.hpp`）

`winpp::String`（别名 `winpp::string`）是项目自有的高性能 UTF-8 字符串类，库内所有返回文本统一使用它：

- 内部为连续的 UTF-8 字节存储，`c_str()` 以 `'\0'` 结尾；
- SSO 内联 15 字节，短字符串不分配堆内存；移动构造/赋值 O(1) 窃取缓冲；
- `size()` / `length()` 为字节数，`CodePointCount()` 为 Unicode 码点数，`IsValidUtf8()` 校验合法性；
- 支持 `append` / `operator+=` / `reserve` / `shrink_to_fit` / `resize` / `substr` / `find` / `compare`；
- 可隐式转换为 `StringView`，可与 `StringView`、`const char*`、`std::string` 比较；`to_string()` 显式转回 `std::string`。

```cpp
winpp::String s = "中文";
s += "文本";
winpp::String part = s.substr(0, 6);   // 按 UTF-8 字节截取
std::string std_s = s.to_string();     // 需要 std::string 时显式转换
```

#### 转换函数与 WideString

```cpp
WINPP_NODISCARD WINPP_API winpp::String  ToUtf8(WStringView w);
WINPP_NODISCARD WINPP_API std::wstring ToWide(StringView u8);
```

```cpp
class WideString {
public:
    explicit WideString(StringView u8);
    const wchar_t* c_str() const noexcept;
    operator const wchar_t*() const noexcept;   // 可直接传给 Win32
    const std::wstring& str() const noexcept;
};
```

```cpp
const winpp::String u8 = winpp::ToUtf8(winpp::WStringView(L"你好"));
winpp::WideString ws("你好");
::MessageBoxW(nullptr, ws, L"标题", MB_OK);   // 隐式转换
```

> `WideString` 持有转换结果，`c_str()` 的生命周期跟随对象本身。

---

### 3.7 统一 Handle 机制

对外资源统一用 `winpp::handle`（别名 `winpp::Handle`）表示，它是一个只有两个公开字段的结构体：

```cpp
struct handle {
    unsigned long long HandleID;  // 表内唯一编号，0 表示无效
    HandleKind         kind;      // 资源类别（file/process/registry/window/...）
};
```

- 无业务成员函数；所有操作由命名空间自由函数完成（`fs::ReadText(h)`、`ui::SetTitle(h, ...)`、`gdi::TextOut(h, ...)` 等）。
- 真实资源在内部句柄表的 `InternalXXHandle` 中；`HandleID` 指向表项，`kind` 指定实际类型，查表时核对表项真实 kind。
- 拷贝共享同一资源（引用计数）；最后一个副本析构时释放资源并回收槽位。`winpp::close(h)` 提前放弃当前引用，`winpp::IsValid(h)` 检查有效性。
- 内部表按 kind 维护复用池；`HandleID = (generation << 32) | (slot + 1)`，槽位复用递增 generation，保证存活 Handle 的 ID 唯一、旧 Handle 失效。
- 工厂函数返回 `result<handle>`，失败返回 `error`；无效或类型不符的操作返回错误码 6。

## 4. 文件系统（`winpp::fs`）

- `fs::open(StringView path, access acc)` → `result<handle>`（`HandleKind::file`）。
- 文件句柄自由函数：`fs::ReadText(h)`、`fs::ReadAll(h)`、`fs::write(h, data)`、`fs::GetSize(h)`、`fs::GetNative(h)`。
- 路径工具不变：`fs::join`、`fs::GetFullPath`、`fs::exists`、`fs::remove`、`fs::GetKnownFolder`。
- `access` 仍为 `read` / `write` / `read_write`。

## 5. 进程（`winpp::sys`）

- `sys::run(opts)` → `result<ProcessResult>`（同步执行，值对象，不进句柄表）。
- `sys::process::spawn(opts)` → `result<handle>`（`HandleKind::process`）。
- 进程句柄自由函数：`sys::wait(h)`、`sys::kill(h, exit_code)`、`sys::GetCapturedStdout(h)`、`sys::GetCapturedStderr(h)`、`sys::GetNative(h)`。
- `ProcessOptions` / `ProcessResult` 字段保持不变（`command_line`、`working_dir`、`capture_stdout`、`capture_stderr` / `exit_code`、`out`、`err`）。

## 6. 界面（`winpp::ui`）

- `ui::window::create(opts)` → `result<handle>`（`HandleKind::window`）；`button::create` / `edit::create` / `ListBox::create(parentHandle, ...)` 返回 `result<handle>`，`parent` 为窗口 Handle。
- 消息处理器：`std::function<LRESULT(winpp::handle, UINT, WPARAM, LPARAM)>`，由 `ui::on(h, msg, fn)` / `ui::off(h, msg)` 注册和注销。
- 窗口操作：`ui::show(h)` / `hide(h)` / `close(h)` / `SetTitle(h, ...)` / `run(h)` / `GetNative(h)`。
- 控件操作：`ui::SetText` / `GetText` / `SetEnabled` / `show` / `hide` / `GetNative`；ListBox 专用 `AddItem` / `GetCount` / `GetItem` / `GetSelection` / `SetSelection`。
- `ui::TrayIcon::create(ownerHandle, id, tooltip, icon)` → `result<handle>`；`RemoveTrayIcon` / `SetTrayTooltip` / `IsTrayIconAdded`。
- `ui::EnableDpiAwareness()`、`GetWindowDpi(HWND)`，以及窗口重载 `GetWindowDpi(handle)`；`MessageLoop()`；`ShowMessageBox(HWND, ...)`；剪贴板 `GetClipboardText` / `SetClipboardText` 不变。

## 7. 系统工具（`winpp::sys` / `winpp::ui` / `winpp::com`）

### 7.1 注册表（`sys::key`）

- `sys::key::open(root, subkey, access = KEY_READ)` / `sys::key::create(root, subkey, access = KEY_WRITE)` 返回 `result<handle>`（`HandleKind::registry`）。
- 注册表句柄自由函数：`GetString` / `GetDword` / `SetString` / `SetDword` / `RemoveValue` / `RemoveSubkey` / `RemoveTree` / `GetKeyNative`，均以 `const handle&` 为第一参数。
- 环境变量与时间接口未变（见下节及 `docs/API.md`）。

### 7.2 环境变量

```cpp
WINPP_NODISCARD result<winpp::String> GetEnv(StringView name);
WINPP_NODISCARD result<void>        SetEnv(StringView name, StringView value);
WINPP_NODISCARD result<void>        UnsetEnv(StringView name);

// 展开 %VAR% 引用
WINPP_NODISCARD winpp::String ExpandEnv(StringView input);
```

```cpp
winpp::sys::SetEnv("MY_VAR", "hello");
auto v = winpp::sys::GetEnv("MY_VAR");          // "hello"
auto p = winpp::sys::ExpandEnv("%MY_VAR%\\a");  // "hello\\a"
```

### 7.3 时间

```cpp
struct SystemTime {
    unsigned short year;
    unsigned short month;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned short millisecond;
};

WINPP_NODISCARD SystemTime NowLocal();
WINPP_NODISCARD SystemTime NowUtc();
WINPP_NODISCARD unsigned long long NowUnixMillis();
WINPP_NODISCARD winpp::String FormatTime(const SystemTime& t);   // "YYYY-MM-DD HH:MM:SS"
```

### 7.4 剪贴板（`ui`）

```cpp
WINPP_NODISCARD result<winpp::String> GetClipboardText();
WINPP_NODISCARD result<void>        SetClipboardText(StringView GetText);
```

> 依赖桌面会话；无桌面时 `SetClipboardText` 会失败。

### 7.5 COM（`com`）

```cpp
WINPP_NODISCARD result<void> initialize();   // CoInitializeEx(STA)
void uninitialize();

template <class T>
class ComPtr {
public:
    ComPtr() noexcept;
    explicit ComPtr(T* p) noexcept;
    ComPtr(ComPtr&&) noexcept;
    ComPtr& operator=(ComPtr&&) noexcept;
    ~ComPtr();

    T*  get() const noexcept;
    T** put() noexcept;
    T*  operator->() const noexcept;
    explicit operator bool() const noexcept;

    void reset(T* p = nullptr) noexcept;
    T*   detach() noexcept;
};

template <class T>
WINPP_NODISCARD result<ComPtr<T>> create(REFCLSID clsid, REFIID iid);
```

```cpp
winpp::com::initialize();
auto shell = winpp::com::create<IShellLinkW>(CLSID_ShellLink, IID_IShellLinkW);
if (shell) {
    // shell->SetPath(...)
}
winpp::com::uninitialize();
```

> `create()` 显式传 IID，因为 MinGW 的 GCC 不支持 `__uuidof` 扩展。

---

### 7.6 Windows 服务（`sys/service.hpp`）

- 句柄：`OpenServiceManager(access = SC_MANAGER_CONNECT)` → `result<handle>`（`HandleKind::service_manager`）；`ServiceOpen(manager, name, access = SERVICE_QUERY_STATUS)` / `ServiceCreate(manager, ServiceCreateOptions)` → `result<handle>`（`HandleKind::service`）。
- 操作：`ServiceDelete`、`ServiceStart`、`ServiceControl`、`ServiceStop`、`ServicePause`、`ServiceContinue`、`ServiceQueryStatus`、`ServiceQueryConfig`、`ServiceChangeConfig`；原生句柄 `ServiceGetNative(h)`。
- 数据结构：`ServiceStatus`、`ServiceConfig`、`ServiceCreateOptions`、`ServiceChangeOptions` 与 `ServiceState`、`ServiceStartType`、`ServiceErrorControl`、`ServiceControlCode`。
- 所有服务操作按 Handle.kind 校验；无效/错类型返回错误码 6。管理操作通常需要管理员权限。

### 7.7 DLL / 模块加载（`sys/module.hpp`）

- 模块句柄 `HandleKind::module`，`InternalModuleHandle` 记录 `HMODULE` 与所有权：`ModuleLoad` / `ModuleLoadEx` 拥有模块（最后 handle 释放时 `FreeLibrary`），`ModuleOpen` / `ModuleMain` 不拥有。
- 函数：`ModuleLoad(path)`、`ModuleLoadEx(path, flags = 0)`、`ModuleOpen(name)`、`ModuleMain()`、`ModuleSymbol(module, name) -> result<FARPROC>`、`ModulePath(module) -> result<String>`、`ModuleGetNative(module) -> result<HMODULE>`。
- 空路径/空符号名返回 87；无效或错 kind 返回 6；`ModuleOpen` 的非拥有句柄在外部卸载模块后可能失效，调用方需保证生命周期。

### 7.8 内存管理（`mem/memory.hpp`）

- 内存句柄 `HandleKind::memory`，`InternalMemoryHandle` 自动释放：`mem::alloc(size, protection = read_write)`（VirtualAlloc，零初始化虚拟区域）与 `mem::AllocHeap(size, flags = 0)`（进程默认堆 HeapAlloc）。
- 查询/修改：`GetPointer`、`GetSize`、`protect`（仅虚拟内存，返回旧保护值）、`query`（VirtualQuery → `MemoryInfo`）、`lock` / `unlock`（仅虚拟内存）、`GetStatus()`（GlobalMemoryStatusEx → `MemoryStatus`）、`PageSize()` / `AllocationGranularity()`。
- `Protection` 枚举：`no_access` / `read_only` / `read_write` / `write_copy` / `execute` / `execute_read` / `execute_read_write` / `execute_write_copy`。
- size 为 0 返回 87；堆块不接受 `protect`/`lock`/`unlock`（返回 87）；无效/错 kind 返回 6。

### 7.9 安全令牌（`sys/token.hpp`）

- 句柄 `HandleKind::token` + `InternalTokenHandle`（拥有 HANDLE，最后释放 CloseHandle）；工厂：`TokenOpenProcess(access = TOKEN_QUERY)` / `TokenOpenProcess(processHandle, access)`、`TokenOpenThread(access, openAsSelf = false)`、`TokenDuplicate(token, desiredAccess = TOKEN_ALL_ACCESS, TokenType, ImpersonationLevel)`。
- 查询：`TokenQuery(token, infoClass)`（两段缓冲，兼容 ERROR_INSUFFICIENT_BUFFER/ERROR_BAD_LENGTH）、`TokenElevated`、`TokenUserSid`、`TokenPrivilegeValue`、`TokenHasPrivilege`、`TokenGetNative`。
- 修改/模拟：`TokenSetPrivilege(token, name, enable = true)`（ERROR_NOT_ALL_ASSIGNED → 1300）、`TokenImpersonate`、`TokenRevertToSelf`。
- 错误：无效/错 kind 返回 6；空权限名返回 87；`TokenOpenThread` 无线程令牌返回 1008。未封装 SID/组类型化枚举、CreateRestrictedToken、LogonUser/CreateProcessAsUser、ACL/安全描述符。

## 8. GDI 绘制（`winpp::gdi`）

- 工厂返回 `result<handle>`：`DeviceContext::borrow(HDC)`、`DeviceContext::FromWindow(HWND)`、`DeviceContext::CreateCompatible(HDC)`（`device_context`）；`BackBuffer::create(HDC, w, h)`（`back_buffer`）；`MakePen` / `MakeSolidBrush` / `MakeFont`（`pen` / `brush` / `font`）。
- 绘制/状态操作自由函数（均核对 Handle.kind）：`FillRect(dc, rc, brushHandle)`、`TextOut`、`TextRect`、`SetTextColor`、`SetBkMode`、`SetBkColor`、`DrawRectangle`、`DrawLine`、`DrawEllipse`、`flush(backBuffer, x, y)`。
- 原生句柄：`GetDc(dcOrBackBuffer)` → `result<HDC>`；`GetObject(penOrBrushOrFont)` → `result<HGDIOBJ>`。
- `gdi::ObjectSelector(dcHandle, objHandle)` 析构时自动恢复原对象；`GetOld()` 返回旧 `HGDIOBJ`。
- COM 仍是独立的带类型智能指针 `com::ComPtr<T>`，不进入句柄表。

## 9. IO 流（`winpp::io`）

- 控制台标准句柄：`GetConsoleIn()` / `GetConsoleOut()` / `GetConsoleErr()` 返回 `result<handle>`（`HandleKind::console`，包装 `InternalConsoleHandle`，不关闭标准句柄）。
- 层次：`Stream` → `InStream` / `OutStream` → `FileInStream` / `ConsoleInStream` / `FileOutStream` / `ConsoleOutStream` → `SyncFileInStream` / `AsyncFileInStream` / `SyncConsoleInStream` / `AsyncConsoleInStream` / `SyncFileOutStream` / `AsyncFileOutStream` / `SyncConsoleOutStream` / `AsyncConsoleOutStream`。
- 构造：File 版传 `HandleKind::file` 句柄；Console 版传 `GetConsole*` 句柄（ConsoleIn 只接受 input，ConsoleOut 接受 output/error）。`Stream::IsValid()`/`GetHandle()` 为公共基类接口；流内部拷贝句柄保活，不单独关闭文件。
- API 冻结：`InStream` 定义 `Read(void*, size)`、`Read(maxBytes)`、`ReadAll()`、`ReadAsync(maxBytes)`、`ReadAllAsync()`；`OutStream` 定义 `Write`、`Write(StringView)`、`WriteAll`、`Flush`、`WriteAsync`、`WriteAllAsync`、`FlushAsync`。所有 In/Out 派生类共享相应公共 API，只覆盖受保护虚钩子。
- Sync 直接阻塞调用 Win32；Async 通过全局线程池（4–16 线程，惰性创建）上的每流串行队列按提交顺序执行；`IoTask<T>` 提供 `IsValid/IsReady/WaitFor/Wait/Get`（可拷贝、共享状态、单消费）。任务持有句柄副本，流先销毁不中断操作。
- 错误：无效/错 kind/错方向返回错误码 6；`Read` 返回 0/空 vector 表示 EOF；`Write` 可能返回部分字节数；`WriteAll` 遇 0 字节写入返回 29；`IoTask` 无效/重复 Wait 使用 `WinPPErrorCode::invalidTask` / `taskConsumed`。
- `Stream::flush()`：显式等待当前实例队列中调用前已提交的全部任务完成（队尾无 I/O 屏障）；Sync 流立即成功，Async 流阻塞到此前任务全部完成，屏障之后新提交的任务不在本次等待范围；无效流返回 6。区别于 `OutStream::Flush()`（文件 FlushFileBuffers / 控制台无操作）。
- 限制：无取消/超时终止；控制台异步读会占用线程池线程；同一句柄同时挂 In+Out 流之间不串行；`ReadAll` 读控制台直到 EOF。

## 10. 网络（`winpp::net`）

- 头文件 `include/winpp/net/socket.hpp`；句柄 `HandleKind::socket` + `InternalSocketHandle`（拥有 `SOCKET`，最后释放 `closesocket`）；`WinsockState` 引用计数自动 `WSAStartup(2.2)`/`WSACleanup`；错误码来自 `WSAGetLastError()`。
- 类型：`AddressFamily`（unspecified/inet/inet6）、`SocketType`（stream/datagram/raw）、`Protocol`（unspecified/tcp/udp）、`ShutdownHow`、`Endpoint`（`sockaddr_storage storage` + `length`）。
- API：`OpenSocket`、`BindSocket`（host/port 或 Endpoint）、`ListenSocket`、`AcceptSocket`、`ConnectSocket`、`SendSocket`、`SendAllSocket`、`ReceiveSocket`、`SendToSocket`、`ReceiveFromSocket`、`ShutdownSocket`、`SetSocketOption`、`GetSocketOption`、`SetSocketTimeout`、`SetSocketNonBlocking`、`SetSocketReuseAddress`、`SetSocketNoDelay`、`GetSocketLocalEndpoint`、`GetSocketPeerEndpoint`、`ResolveHost`、`EndpointFamily/Port/Host`、`SocketGetNative`。
- 当前为 Winsock TCP/UDP 常用能力；不含 Overlapped/IOCP 异步、WinHTTP/WinInet、TLS。构建需链接 `ws2_32`；网络测试已通过。

## 11. 兼容层（`winpp::compat`）

用户代码通常不需要直接碰这一层，但以下别名是公开的：

| 别名 | C++17+ | C++11/14 |
| --- | --- | --- |
| `winpp::StringView` | `std::string_view` | 自研只读视图 |
| `winpp::WStringView` | `std::wstring_view` | 自研只读视图 |
| `winpp::span<T>` | `std::span`（C++20+） | 自研只读视图 |

自研 `StringView` 提供：`data` / `GetSize` / `length` / `empty` / `begin` / `end` / `operator[]` / `front` / `back` / `substr` / `find` / `compare` / `to_string` / 比较运算符。

> `StringView` 不拥有内存，只接受「活得比它久」的源。

---

## 12. 错误码参考

| 错误码 | 含义 | 判定函数 |
| --- | --- | --- |
| 2 | `ERROR_FILE_NOT_FOUND` | `IsNotFound()` |
| 5 | `ERROR_ACCESS_DENIED` | `IsAccessDenied()` |
| 6 | `ERROR_INVALID_HANDLE` | — |
| 183 | `ERROR_ALREADY_EXISTS` | `IsAlreadyExists()` |

`message()` 在 `FormatMessageW` 失败时会返回 `"未知错误（Win32 错误码 N）"`。

---

## 13. 已知限制

| 限制 | 说明 | 后续计划 |
| --- | --- | --- |
| `run` 输出编码 | 按原始字节返回，不做代码页转换。cmd 内置命令输出 OEM 代码页，中文直接按 UTF-8 打印会乱码 | 可加 `codepage` 选项或 `oem_to_utf8()` |
| `spawn` 不捕获输出 | `capture_*` 仅对 `run` 生效 | 后续版本 |
| `GetKnownFolder` 用 CSIDL | `SHGetFolderPathW`，未使用 `KNOWNFOLDERID` | 后续增强 |
| 文件共享模式 | 固定 `FILE_SHARE_READ`，不支持共享删除 | 后续可配置 |
| 控件无事件回调 | 按钮点击需在窗口的 `WM_COMMAND` 处理器里按 id 分发 | 后续可加 `on_click` |
| 托盘依赖 Shell | 无桌面会话下 `add()` 返回错误 | — |
| 注册表写权限 | 受限进程写 HKCU 会被拒绝（错误码 5） | 由运行环境决定 |
| 剪贴板依赖桌面 | 无桌面会话下 `SetClipboardText` 失败 | 由运行环境决定 |
| `ComPtr` 能力有限 | 仅支持 `CoCreateInstance` 创建，未封装 `QueryInterface` 便捷方法 | 后续可加 |
| GDI 能力有限 | 未封装文本排版、位图加载、路径与几何变换 | 后续可加 |
| 未实现层 | 系统服务（SCM）、DirectX（见 Plan0 §11） | 后续版本 |

---

## 14. 构建集成

当前推荐用 `add_subdirectory` 引入：

```cmake
add_subdirectory(third_party/WinAPI++)
target_link_libraries(app PRIVATE WinAPI++::winpp)
```

构建时选择分发形态：

```bash
cmake -S . -B build -DWINPP_LIBRARY_TYPE=static    # header-only | static | shared
```

> **安装导出（`find_package(WinAPI++ CONFIG)`）尚未实现**：按 Plan0 Q8 的决策，当前只发源码，M6 前后再补安装与包配置。
>
> 动态库模式要求 DLL 与 EXE 使用同一工具链、同一 CRT（`/MD`）、同一 Debug/release 配置。

---

## 15. 版本记录

| 版本 | 日期 | 变更 |
| --- | --- | --- |
| v1.0.0 | 2026-12-24 | 评审修复：错误类别、GDI 保活与返回值检查、控件存活探测、回调重入、进程 stderr/超时、版本统一 |
| v0.8 | 2026-12-24 | 新增高性能 UTF-8 `winpp::String`，库内文本返回统一迁移到 `String` |
| v0.7 | 2026-12-24 | 新增 Windows 服务 API：SCM/Service 句柄、创建/删除/启停/控制/状态/配置查询/修改 |
| v0.6 | 2026-12-24 | 统一 Handle 机制：句柄表 / RAII / 复用池 / 类型核对，工厂返回 result<handle>，操作改为命名空间自由函数 |
| v0.4 | 2026-11-07 | 新增 §8 GDI：DeviceContext / pen / brush / font / ObjectSelector / BackBuffer |
| v0.3 | 2026-11-06 | 新增 §7 系统工具：注册表 / 环境变量 / 时间 / 剪贴板 / COM |
| v0.2 | 2026-11-06 | 新增 §6 界面：window / MessageLoop / DPI / 控件 / ShowMessageBox / TrayIcon |
| v0.1 | 2026-11-06 | 初版，覆盖 M0–M3 已实现接口 |
