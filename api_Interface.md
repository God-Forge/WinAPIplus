# WinAPI++ API 参考

> 版本：v0.5 · 对应设计文档：Plan0 v1.1 · 最后更新：2026-12-06（已同步「大驼峰 + 匈牙利式」命名）
>
> 本文档只描述**已实现并通过测试**的接口。规划中的接口见 Plan0 §11 里程碑。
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
| 返回 | 一律 `std::string`（UTF-8） |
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

    WINPP_NODISCARD std::string message() const;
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
WINPP_NODISCARD WINPP_API std::string FormatWin32Message(unsigned long code);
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

### 3.5 字符串转换（`string.hpp`）

```cpp
WINPP_NODISCARD WINPP_API std::string  ToUtf8(WStringView w);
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
const std::string u8 = winpp::ToUtf8(winpp::WStringView(L"你好"));
winpp::WideString ws("你好");
::MessageBoxW(nullptr, ws, L"标题", MB_OK);   // 隐式转换
```

> `WideString` 持有转换结果，`c_str()` 的生命周期跟随对象本身。

---

## 4. 文件系统（`winpp::fs`）

### 4.1 `access`

```cpp
enum class access {
    read,        // GENERIC_READ,     OPEN_EXISTING（必须存在）
    write,       // GENERIC_WRITE,    CREATE_ALWAYS（不存在则创建、存在则截断）
    read_write   // GENERIC_READ | GENERIC_WRITE, OPEN_ALWAYS
};
```

### 4.2 `file`

```cpp
class WINPP_API file {
public:
    file() noexcept;
    explicit file(HANDLE h) noexcept;

    file(file&&) noexcept;
    file& operator=(file&&) noexcept;
    file(const file&) = delete;
    file& operator=(const file&) = delete;

    bool   IsValid() const noexcept;
    HANDLE GetNative() const noexcept;
    void   close() noexcept;

    WINPP_NODISCARD result<std::string>                ReadText() const;
    WINPP_NODISCARD result<std::vector<unsigned char>> ReadAll() const;
    WINPP_NODISCARD result<void>                       write(StringView data);
    WINPP_NODISCARD result<unsigned long long>         GetSize() const;
};
```

| 方法 | 说明 |
| --- | --- |
| `ReadText()` | 读全部内容为 UTF-8；自动识别 UTF-8 / UTF-16 LE / UTF-16 BE BOM |
| `ReadAll()` | 读全部内容为原始字节 |
| `write(data)` | 从当前文件位置写入 UTF-8 字节 |
| `GetSize()` | 文件大小（字节） |

### 4.3 `open`

```cpp
WINPP_NODISCARD WINPP_API result<file> open(StringView path, access acc);
```

```cpp
auto f = winpp::fs::open("config.json", winpp::fs::access::read);
if (!f) {
    std::printf("打开失败：%s\n", f.error().message().c_str());
    return;
}
auto text = f.value().ReadText();
if (text) std::printf("%s", text.value().c_str());
```

> 注意：`file` 对象在作用域内会持有句柄，**删除文件前必须先让它析构或 `close()`**，否则 `DeleteFileW` 会失败（共享模式未包含 `FILE_SHARE_DELETE`）。

### 4.4 路径工具

```cpp
WINPP_NODISCARD WINPP_API std::string join(StringView a, StringView b);
WINPP_NODISCARD WINPP_API result<std::string> GetFullPath(StringView p);
WINPP_NODISCARD WINPP_API bool exists(StringView p);
WINPP_NODISCARD WINPP_API result<void> remove(StringView p);
WINPP_NODISCARD WINPP_API result<std::string> GetKnownFolder(int csidl);
```

| 函数 | 说明 |
| --- | --- |
| `join(a, b)` | 拼接路径并补反斜杠；`b` 为绝对路径时直接返回 `b` |
| `GetFullPath(p)` | 展开为绝对路径（`GetFullPathNameW`） |
| `exists(p)` | 文件或目录是否存在 |
| `remove(p)` | 删除文件（`DeleteFileW`） |
| `GetKnownFolder(csidl)` | 取系统已知文件夹，如 `0x001a`（`CSIDL_APPDATA`） |

```cpp
winpp::fs::join("C:\\a", "b");       // "C:\\a\\b"
winpp::fs::join("C:\\a", "D:\\b");   // "D:\\b"

auto appdata = winpp::fs::GetKnownFolder(0x001a);  // CSIDL_APPDATA
```

---

## 5. 进程（`winpp::sys`）

### 5.1 `ProcessOptions`

```cpp
struct ProcessOptions {
    StringView command_line;     // 完整命令行（含程序名）
    StringView working_dir;      // 空表示继承当前目录
    bool        capture_stdout = false;
    bool        capture_stderr = false;
};
```

### 5.2 `ProcessResult`

```cpp
struct ProcessResult {
    unsigned long exit_code = 0;
    std::string   out;   // 仅 capture_stdout 时有效
    std::string   err;   // 仅 capture_stderr 时有效
};
```

### 5.3 `run`

```cpp
WINPP_NODISCARD WINPP_API result<ProcessResult> run(const ProcessOptions& opts);
```

同步执行命令并等待结束；内部用两个线程分别读 stdout/stderr，避免管道互相阻塞。

```cpp
winpp::sys::ProcessOptions opts;
opts.command_line   = "cmd /c echo hello";
opts.capture_stdout = true;

auto r = winpp::sys::run(opts);
if (r) {
    std::printf("退出码 %lu，输出：%s\n", r.value().exit_code, r.value().out.c_str());
}
```

### 5.4 `process`

```cpp
class WINPP_API process {
public:
    process() noexcept;
    process(process&&) noexcept;
    process& operator=(process&&) noexcept;
    process(const process&) = delete;
    process& operator=(const process&) = delete;
    ~process();

    WINPP_NODISCARD static result<process> spawn(const ProcessOptions& opts);

    bool   IsValid() const noexcept;
    HANDLE GetNative() const noexcept;

    WINPP_NODISCARD result<unsigned long> wait() noexcept;
    void kill(unsigned long exit_code = 1) noexcept;

    const std::string& GetCapturedStdout() const noexcept;
    const std::string& GetCapturedStderr() const noexcept;
};
```

```cpp
auto p = winpp::sys::process::spawn(opts);
if (p) {
    auto code = p.value().wait();
    if (code) std::printf("退出码 %lu\n", code.value());
}
```

> `spawn` 目前**不支持**捕获输出：`capture_stdout` / `capture_stderr` 只对 `run()` 生效。

---

## 6. 界面（`winpp::ui`）

> GUI 层全部头文件内联，三种分发形态行为一致，不产生导出符号。

### 6.1 `WindowOptions`

```cpp
struct WindowOptions {
    StringView   title;
    int           width  = 800;
    int           height = 600;
    unsigned long style  = WS_OVERLAPPEDWINDOW;
    bool          center = true;
};
```

### 6.2 `window`

```cpp
class window {
public:
    typedef std::function<LRESULT(window&, UINT, WPARAM, LPARAM)> handler;

    window() noexcept;
    window(window&&) noexcept;
    window& operator=(window&&) noexcept;
    window(const window&) = delete;
    window& operator=(const window&) = delete;
    ~window();

    static result<window> create(const WindowOptions& opts);

    bool IsValid() const noexcept;
    HWND GetNative() const noexcept;

    void show(int cmd = SW_SHOW) noexcept;
    void hide() noexcept;
    void close() noexcept;
    void SetTitle(StringView title);

    void on(UINT msg, handler h);
    void off(UINT msg);

    int run();
};
```

| 方法 | 说明 |
| --- | --- |
| `create(opts)` | 注册窗口类（进程内首次）并创建窗口 |
| `IsValid()` | 窗口是否仍然有效 |
| `GetNative()` | 取 `HWND` |
| `show` / `hide` / `close` | 显示、隐藏、投递 `WM_CLOSE` |
| `SetTitle` | 设置标题（UTF-8 入参） |
| `on(msg, h)` | 注册消息处理器；未注册的消息走 `DefWindowProcW` |
| `off(msg)` | 注销处理器 |
| `run()` | 局部消息循环，收到 `WM_QUIT` 返回 |

```cpp
winpp::ui::WindowOptions opts;
opts.title = "示例窗口";
opts.width = 640;
opts.height = 480;

auto w = winpp::ui::window::create(opts);
if (!w) return 1;

w.value().on(WM_CLOSE, [](winpp::ui::window& self, UINT, WPARAM, LPARAM) -> LRESULT {
    ::DestroyWindow(self.GetNative());
    return 0;
});

w.value().show();
return w.value().run();
```

### 6.3 `MessageLoop`

```cpp
int MessageLoop();
```

全局消息循环，不绑定具体窗口。

### 6.4 DPI

```cpp
void EnableDpiAwareness();
unsigned int GetWindowDpi(HWND hwnd);
```

- `EnableDpiAwareness()`：优先 `SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2)`，失败降级为 `SetProcessDPIAware`。
- `GetWindowDpi(hwnd)`：`GetDpiForWindow`，老系统回退到设备上下文，默认 96。

### 6.5 控件

```cpp
class control {
public:
    bool IsValid() const noexcept;
    HWND GetNative() const noexcept;

    void SetText(StringView GetText);
    std::string GetText() const;
    void SetEnabled(bool on);
    void show(int cmd = SW_SHOW);
    void hide() noexcept;
};

class button : public control {
public:
    static result<button> create(HWND parent, StringView GetText, int id,
                                 int x, int y, int w, int h);
};

class edit : public control {
public:
    static result<edit> create(HWND parent, StringView GetText, int id,
                               int x, int y, int w, int h);
};

class ListBox : public control {
public:
    static result<ListBox> create(HWND parent, int id, int x, int y, int w, int h);

    void        AddItem(StringView GetText);
    int         GetCount() const;
    std::string GetItem(int index) const;
    int         GetSelection() const;
    void        SetSelection(int index);
};
```

```cpp
auto btn = winpp::ui::button::create(w.value().GetNative(), "点我", 1001, 10, 10, 120, 32);
auto ed  = winpp::ui::edit::create(w.value().GetNative(), "初始内容", 1002, 10, 60, 200, 28);
auto lb  = winpp::ui::ListBox::create(w.value().GetNative(), 1003, 10, 100, 160, 120);

lb.value().AddItem("第一项");
```

> 控件没有事件回调封装：按钮点击需在窗口的 `WM_COMMAND` 处理器里按 `id` 分发。

### 6.6 `ShowMessageBox`

```cpp
int ShowMessageBox(HWND owner, StringView GetText, StringView caption,
                unsigned int type = MB_OK | MB_ICONINFORMATION);
```

返回值语义与 `MessageBoxW` 一致（`IDOK` / `IDCANCEL` / `IDYES` 等）。

### 6.7 `TrayIcon`

```cpp
class TrayIcon {
public:
    TrayIcon() noexcept;
    ~TrayIcon();

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    result<void> add(HWND owner, unsigned int id, StringView tooltip, HICON icon = nullptr);
    void remove();
    void SetTooltip(StringView tooltip);

    bool IsAdded() const noexcept;
};
```

> 托盘依赖 Shell 环境；无桌面会话下 `add()` 会返回错误。回调消息固定为 `WM_APP + 1`。

---

## 7. 系统工具（`winpp::sys` / `winpp::ui` / `winpp::com`）

### 7.1 注册表（`sys::key`）

```cpp
class key {
public:
    key() noexcept;
    explicit key(HKEY h) noexcept;
    key(key&&) noexcept;
    key& operator=(key&&) noexcept;
    key(const key&) = delete;
    key& operator=(const key&) = delete;
    ~key();

    bool IsValid() const noexcept;
    HKEY GetNative() const noexcept;

    static result<key> open(HKEY root, StringView subkey, unsigned long access = KEY_READ);
    static result<key> create(HKEY root, StringView subkey, unsigned long access = KEY_WRITE);

    WINPP_NODISCARD result<std::string>   GetString(StringView name) const;
    WINPP_NODISCARD result<unsigned long> GetDword(StringView name) const;

    WINPP_NODISCARD result<void> SetString(StringView name, StringView value);
    WINPP_NODISCARD result<void> SetDword(StringView name, unsigned long value);

    WINPP_NODISCARD result<void> RemoveValue(StringView name);
    WINPP_NODISCARD result<void> RemoveSubkey(StringView subkey);
    WINPP_NODISCARD result<void> RemoveTree(StringView subkey);
};
```

```cpp
auto k = winpp::sys::key::create(HKEY_CURRENT_USER, "Software\\MyApp", KEY_ALL_ACCESS);
if (k) {
    k.value().SetString("Name", "演示");
    auto v = k.value().GetString("Name");
}
```

> 部分受限进程只能读注册表，写操作会返回 `ERROR_ACCESS_DENIED`（错误码 5）。

### 7.2 环境变量

```cpp
WINPP_NODISCARD result<std::string> GetEnv(StringView name);
WINPP_NODISCARD result<void>        SetEnv(StringView name, StringView value);
WINPP_NODISCARD result<void>        UnsetEnv(StringView name);

// 展开 %VAR% 引用
WINPP_NODISCARD std::string ExpandEnv(StringView input);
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
WINPP_NODISCARD std::string FormatTime(const SystemTime& t);   // "YYYY-MM-DD HH:MM:SS"
```

### 7.4 剪贴板（`ui`）

```cpp
WINPP_NODISCARD result<std::string> GetClipboardText();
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

## 8. GDI 绘制（`winpp::gdi`）

### 8.1 `DeviceContext`

```cpp
class DeviceContext {
public:
    DeviceContext() noexcept;
    explicit DeviceContext(HDC h) noexcept;
    DeviceContext(DeviceContext&&) noexcept;
    DeviceContext& operator=(DeviceContext&&) noexcept;
    DeviceContext(const DeviceContext&) = delete;
    ~DeviceContext();

    bool IsValid() const noexcept;
    HDC  GetNative() const noexcept;

    static DeviceContext borrow(HDC h) noexcept;                 // 借用外部 DC，析构不释放
    static result<DeviceContext> FromWindow(HWND hwnd);         // GetDC / ReleaseDC
    static result<DeviceContext> CreateCompatible(HDC src);     // CreateCompatibleDC / DeleteDC

    void release() noexcept;

    void FillRect(const RECT& rc, HBRUSH brush) noexcept;
    void TextOut(int x, int y, StringView GetText);
    void TextRect(const RECT& rc, StringView GetText, unsigned format = DT_LEFT);
    void SetTextColor(COLORREF color) noexcept;
    void SetBkMode(int mode) noexcept;
    void SetBkColor(COLORREF color) noexcept;
    void DrawRectangle(const RECT& rc) noexcept;
    void DrawLine(int x1, int y1, int x2, int y2) noexcept;
    void DrawEllipse(const RECT& rc) noexcept;
};
```

| 工厂 | 说明 |
| --- | --- |
| `borrow(h)` | 借用，不负责释放（如 `BeginPaint` 的 DC） |
| `FromWindow(hwnd)` | 窗口 DC，析构时 `ReleaseDC`；`hwnd` 为 `nullptr` 表示屏幕 DC |
| `CreateCompatible(src)` | 内存 DC，析构时 `DeleteDC` |

### 8.2 画笔 / 画刷 / 字体

```cpp
typedef BasicHandle<pen_traits>   pen;
typedef BasicHandle<brush_traits> brush;
typedef BasicHandle<font_traits>  font;

WINPP_NODISCARD result<pen>   MakePen(COLORREF color, int width = 1, int style = PS_SOLID);
WINPP_NODISCARD result<brush> MakeSolidBrush(COLORREF color);
WINPP_NODISCARD result<font>  MakeFont(StringView face, int height,
                                          int weight = FW_NORMAL);
```

```cpp
auto brush = winpp::gdi::MakeSolidBrush(RGB(0, 120, 215));
auto pen   = winpp::gdi::MakePen(RGB(255, 0, 0), 2);
auto font  = winpp::gdi::MakeFont("Segoe UI", 24);
```

### 8.3 `ObjectSelector`

```cpp
class ObjectSelector {
public:
    ObjectSelector(HDC hdc, HGDIOBJ obj) noexcept;
    ~ObjectSelector();       // 自动恢复原对象
    HGDIOBJ GetOld() const noexcept;
};
```

```cpp
{
    winpp::gdi::ObjectSelector sel(hdc, font.value().get());
    // 此作用域内使用该字体绘制
}
// 退出后自动恢复原字体
```

### 8.4 双缓冲 `BackBuffer`

```cpp
class BackBuffer {
public:
    static result<BackBuffer> create(HDC target, int width, int height);

    bool IsValid() const noexcept;
    HDC  GetNative() const noexcept;

    void flush(int x = 0, int y = 0) noexcept;
};
```

```cpp
w.value().on(WM_PAINT, [](winpp::ui::window& self, UINT, WPARAM, LPARAM) -> LRESULT {
    PAINTSTRUCT ps;
    HDC hdc = ::BeginPaint(self.GetNative(), &ps);

    RECT rc;
    ::GetClientRect(self.GetNative(), &rc);

    auto bb = winpp::gdi::BackBuffer::create(hdc, rc.right, rc.bottom);
    if (bb) {
        auto mem = winpp::gdi::DeviceContext::borrow(bb.value().GetNative());

        auto bg = winpp::gdi::MakeSolidBrush(RGB(32, 32, 32));
        if (bg) mem.FillRect(rc, bg.value().get());

        mem.SetTextColor(RGB(240, 240, 240));
        mem.SetBkMode(TRANSPARENT);
        mem.TextOut(10, 10, "hello");

        bb.value().flush();
    }

    ::EndPaint(self.GetNative(), &ps);
    return 0;
});
```

---

## 9. 兼容层（`winpp::compat`）

用户代码通常不需要直接碰这一层，但以下别名是公开的：

| 别名 | C++17+ | C++11/14 |
| --- | --- | --- |
| `winpp::StringView` | `std::string_view` | 自研只读视图 |
| `winpp::WStringView` | `std::wstring_view` | 自研只读视图 |
| `winpp::span<T>` | `std::span`（C++20+） | 自研只读视图 |

自研 `StringView` 提供：`data` / `GetSize` / `length` / `empty` / `begin` / `end` / `operator[]` / `front` / `back` / `substr` / `find` / `compare` / `to_string` / 比较运算符。

> `StringView` 不拥有内存，只接受「活得比它久」的源。

---

## 10. 错误码参考

| 错误码 | 含义 | 判定函数 |
| --- | --- | --- |
| 2 | `ERROR_FILE_NOT_FOUND` | `IsNotFound()` |
| 5 | `ERROR_ACCESS_DENIED` | `IsAccessDenied()` |
| 6 | `ERROR_INVALID_HANDLE` | — |
| 183 | `ERROR_ALREADY_EXISTS` | `IsAlreadyExists()` |

`message()` 在 `FormatMessageW` 失败时会返回 `"未知错误（Win32 错误码 N）"`。

---

## 11. 已知限制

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

## 12. 构建集成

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

## 13. 版本记录

| 版本 | 日期 | 变更 |
| --- | --- | --- |
| v0.4 | 2026-11-07 | 新增 §8 GDI：DeviceContext / pen / brush / font / ObjectSelector / BackBuffer |
| v0.3 | 2026-11-06 | 新增 §7 系统工具：注册表 / 环境变量 / 时间 / 剪贴板 / COM |
| v0.2 | 2026-11-06 | 新增 §6 界面：window / MessageLoop / DPI / 控件 / ShowMessageBox / TrayIcon |
| v0.1 | 2026-11-06 | 初版，覆盖 M0–M3 已实现接口 |
