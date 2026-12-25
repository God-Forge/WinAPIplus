# WinAPI++

把 Win32 API 包成「现代 C++ 该有的样子」——RAII 管资源、result 管错误、UTF-8 管字符串、原生句柄随时可拿。

设计文档见 [Plan0.md](Plan0.md)，逐函数 API 参考（参数 / 返回值 / 作用 / 位置）见 [docs/API.md](docs/API.md)。

---

## 当前状态

**M0–M7 全部里程碑完成**：兼容层、核心类型、文件层、进程层、界面层、系统工具、GDI 绘制全部就位。

| 验证项 | 结果 |
| --- | --- |
| MinGW-w64 g++ 15.3 × C++11/17/23 × header-only/static/shared | 9 / 9 通过 |
| CMake 4.5 构建：MinGW 三形态（含 ctest） | 3 / 3 通过 |
| CMake 4.5 构建：MSVC 三形态（含 ctest） | 3 / 3 通过 |
| 编译警告 | 0 |
| 单元测试 | **105 个用例 / 871 个断言全绿** |

已实现的能力：

| 层 | 内容 |
| --- | --- |
| 核心 | `result<T>`（含 `map` / `AndThen`）、`WINPP_TRY`、`error`、`BasicHandle`、UTF-8 ↔ UTF-16 |
| 字符串 | `winpp::String`（别名 `string`）：UTF-8 内部存储、15 字节 SSO、移动语义、`CodePointCount` / `IsValidUtf8` / `append` / `substr` / `find` / `to_string` |
| 文件 | `fs::open` / `ReadText` / `ReadAll` / `write` / `GetSize`、`fs::join` / `GetFullPath` / `exists` / `remove` / `GetKnownFolder` |
| 进程 | `sys::run`（捕获 stdout/stderr）、`sys::process::spawn` / `wait` / `kill` |
| 界面 | `ui::window` / `MessageLoop` / DPI 感知、`button` / `edit` / `ListBox`、`ShowMessageBox`、`TrayIcon` |
| 系统 | `sys::key`（注册表）、`sys::GetEnv` / `SetEnv` / `ExpandEnv`、`sys::NowLocal` / `NowUnixMillis`、`ui::GetClipboardText`、`com::ComPtr` |
| 服务 | `sys::OpenServiceManager`、`ServiceOpen` / `ServiceCreate` / `ServiceDelete`、`ServiceStart` / `ServiceStop` / `ServiceControl`、`ServiceQueryStatus` / `ServiceQueryConfig` / `ServiceChangeConfig`（`HandleKind::service` / `service_manager`） |
| IO | `winpp::io` 同/异步文件/控制台流：`Stream` / `InStream` / `OutStream`，File/Console × Sync/Async 八个具体类，`GetConsoleIn/Out/Err`、`IoTask`、线程池 + 每流串行队列 |
| 模块 | `sys::ModuleLoad` / `ModuleLoadEx` / `ModuleOpen` / `ModuleMain`、`ModuleSymbol`（GetProcAddress）、`ModulePath`、`ModuleGetNative`（`HandleKind::module`） |
| 内存 | `mem::alloc`（VirtualAlloc）、`mem::AllocHeap`（HeapAlloc）、`GetPointer` / `GetSize` / `protect` / `query` / `lock` / `unlock`、`GetStatus`、`PageSize` / `AllocationGranularity`（`HandleKind::memory`） |
| 网络 | `winpp::net`：Winsock 2 TCP/UDP 套接字（`HandleKind::socket`、自动 WSAStartup/WSACleanup）、`ResolveHost`、`Endpoint`、`SendSocket`/`ReceiveSocket`/`SendToSocket`/`ReceiveFromSocket`、选项/超时/非阻塞、本地/对端端点（需 `ws2_32`） |
| 令牌 | `winpp::sys` 安全令牌：`TokenOpenProcess`/`TokenOpenThread`、`TokenDuplicate`、`TokenQuery`、`TokenElevated`、`TokenUserSid`、`TokenPrivilegeValue`/`TokenSetPrivilege`/`TokenHasPrivilege`、`TokenImpersonate`/`TokenRevertToSelf`、`TokenGetNative`（`HandleKind::token`） |
| 绘制 | `gdi::DeviceContext`、`pen` / `brush` / `font`、`ObjectSelector`、`BackBuffer` 双缓冲 |

---

## 支持矩阵

| 编译器 | 标准 | 说明 |
| --- | --- | --- |
| MSVC（VS2022+） | 仅 C++17 | 固定 `/std:c++17` |
| MinGW-w64 GCC | C++11 / C++17 / C++23 | 要求 GCC ≥ 11、UCRT、posix 线程模型 |

分发形态：`header-only` / `static` / `shared` 三选一，同一份源码。

---

## 高性能 UTF-8 String

库内文本返回值统一使用自有的 `winpp::String`（别名 `winpp::string`），不再依赖 `std::string` 作为返回类型；公共入参仍统一用 `winpp::StringView`（UTF-8）。

```cpp
winpp::String s = "你好";
s += "，WinAPI++";
std::printf("%s (%zu 字节, %zu 码点)\n",
            s.c_str(), s.size(), s.CodePointCount());

winpp::StringView v = s;              // 隐式转为只读视图，可直接传给所有 StringView 入参
winpp::String part = s.substr(0, 6);  // 按 UTF-8 字节截取（前两个汉字）
std::string std_s = s.to_string();    // 需要 std::string 时显式转换
```

- **UTF-8 内部存储**：连续字节缓冲，`c_str()` 保证 `'\0'` 结尾；`IsValidUtf8()` 做严格合法性检查，`CodePointCount()` 统计 Unicode 码点数。
- **高性能**：内联 15 字节 SSO（短字符串不分配堆内存）；移动构造/赋值 O(1) 窃取缓冲；`append` 支持增长扩容并安全处理自引用（`s += s`）。
- **兼容**：可从 `const char*` / `StringView` / `std::string` 构造；隐式转 `StringView`；支持与 `String` / `StringView` / `const char*` / `std::string` 的 `==` / `!=`；`to_string()` 显式转回 `std::string`。
- **接口范围**：`fs::ReadText`、`fs::join`、`sys::GetEnv` / `ExpandEnv`、`sys::FormatTime`、`sys::GetCapturedStdout`、`ui::GetText` / `GetClipboardText`、`ServiceConfig` 字段、`error::message()`、`ToUtf8()` 等全部返回 `winpp::String`。
- 入参仍是 `winpp::StringView`，所以 `std::string` 依然可以直接传给所有函数（UTF-8 内容），无需改调用方式。

---

## 同/异步 IO 流（`winpp::io`）

```cpp
// stdin/stdout 句柄（不关闭进程标准句柄）
auto inH = winpp::io::GetConsoleIn();    // result<handle>，kind=console
auto outH = winpp::io::GetConsoleOut();

// 文件：构造时传入 HandleKind::file 的句柄
winpp::io::SyncFileOutStream out(fileHandle);
out.WriteAll("hello");

winpp::io::AsyncFileInStream in(fileHandle);
auto task = in.ReadAsync(64);            // IoTask<vector<unsigned char>>
if (task.WaitFor(1000)) {
    auto r = task.Wait();                // result<vector<unsigned char>>
}

winpp::io::SyncConsoleOutStream conOut(outH.value());
conOut.WriteAll("hello console\n");
```

```text
Stream
├── InStream  ── FileInStream (SyncFileInStream / AsyncFileInStream)
│              └ ConsoleInStream (SyncConsoleInStream / AsyncConsoleInStream)
└── OutStream ── FileOutStream (SyncFileOutStream / AsyncFileOutStream)
               └ ConsoleOutStream (SyncConsoleOutStream / AsyncConsoleOutStream)
```

- **API 冻结**：`InStream` 统一提供 `Read(void*, size)` / `Read(maxBytes)` / `ReadAll()` / `ReadAsync(maxBytes)` / `ReadAllAsync()`；`OutStream` 统一提供 `Write` / `WriteAll` / `Flush` / `WriteAsync` / `WriteAllAsync` / `FlushAsync`。所有派生类不增加或改变公共 API，只实现受保护虚钩子。
- **控制台**：`GetConsoleIn/Out/Err()` 返回 `HandleKind::console` 的句柄（`InternalConsoleHandle` 记录 stdin/stdout/stderr 方向，不关闭标准句柄）；Console 流构造校验方向：In 只接受 input，Out 接受 output/error。
- **同步**：直接 `ReadFile` / `WriteFile`；异步方法在当前线程执行并返回已完成 `IoTask`。
- **异步**：每流一个 `SerialQueue` + 全局 `ThreadPool`（4–16 线程，惰性创建、进程级单例），同一流的操作严格按提交顺序执行；任务持有句柄副本保活，流对象销毁不打断已提交操作；阻塞方法与 `*Async` 混用也保持顺序。
- **IoTask<T>**：`IsValid` / `IsReady` / `WaitFor(ms)` / `Wait()` / `Get()`；可拷贝共享状态、单消费（重复 `Wait` 返回 `WinPPErrorCode::taskConsumed`）；`IoTask<void>` 用于 `FlushAsync` / `WriteAllAsync`。
- **`Stream::flush()`（队列屏障）**：显式等待当前实例队列中**调用前已提交**的全部异步任务完成，不产生额外 I/O；Sync 流立即成功，Async 流在队尾插入无 I/O 屏障并等待（屏障之后新提交的任务不在本次等待范围）。与 `OutStream::Flush()` 不同：后者是文件 `FlushFileBuffers` / 控制台无操作的数据刷新；Async 输出的 `Flush()` 也会等待其前面的队列任务。无效流的 `flush()` 返回错误码 6。
- **限制**：无取消/超时终止；控制台阻塞读会占用线程池线程直到输入/EOF；同一文件句柄同时挂 In 与 Out 两个流之间不串行；`Write` 可部分写，批量需用 `WriteAll`；`ReadAll` 读控制台直到 EOF（Ctrl+Z）。

---

## DLL / 模块加载（`winpp::sys`）

```cpp
auto mod = winpp::sys::ModuleLoad("kernel32.dll");       // 拥有句柄，最后释放时 FreeLibrary
if (mod) {
    auto sym = winpp::sys::ModuleSymbol(mod.value(), "GetCurrentProcessId");
    if (sym) {
        typedef DWORD (WINAPI *Fn)();
        Fn fn = reinterpret_cast<Fn>(sym.value());
        std::printf("%lu\n", fn());
    }
    auto path = winpp::sys::ModulePath(mod.value());     // result<String>（UTF-8）
}

auto mainMod = winpp::sys::ModuleMain();                 // 非拥有句柄
auto openMod = winpp::sys::ModuleOpen("kernel32.dll");   // 非拥有句柄（不 FreeLibrary）
```

- `HandleKind::module` + `InternalModuleHandle`（保存 `HMODULE` 与 `owner` 标志）；拥有句柄在最后一个副本释放时调用 `FreeLibrary`，`ModuleOpen` / `ModuleMain` 不调用。
- API：`ModuleLoad`、`ModuleLoadEx(path, flags)`、`ModuleOpen`、`ModuleMain`、`ModuleSymbol`（`result<FARPROC>`）、`ModulePath`（自动扩容，上限 32768）、`ModuleGetNative`。
- 空路径/空符号名返回 87；无效/错 kind 返回 6；`ModuleOpen` 的非拥有句柄不保证外部卸载后仍有效。

## 内存管理（`winpp::mem`）

```cpp
auto block = winpp::mem::alloc(4096);                    // VirtualAlloc，零初始化
if (block) {
    auto ptr = winpp::mem::GetPointer(block.value());    // result<void*>
    unsigned char* p = static_cast<unsigned char*>(ptr.value());
    p[0] = 42;
    auto old = winpp::mem::protect(block.value(), winpp::mem::Protection::read_only);
    auto info = winpp::mem::query(block.value());         // MemoryInfo
    winpp::mem::protect(block.value(), winpp::mem::Protection::read_write);
}                                                         // 离开作用域自动 VirtualFree

auto heap = winpp::mem::AllocHeap(256, HEAP_ZERO_MEMORY); // 进程默认堆，析构 HeapFree

auto st = winpp::mem::GetStatus();                        // GlobalMemoryStatusEx
unsigned long page = winpp::mem::PageSize();
```

- `HandleKind::memory` + `InternalMemoryHandle`（基址/大小/后端）：`alloc` 使用 `VirtualAlloc(MEM_COMMIT|MEM_RESERVE)` 并在释放时 `VirtualFree(MEM_RELEASE)`；`AllocHeap` 使用 `HeapAlloc(GetProcessHeap(), flags, size)` 并在释放时 `HeapFree`。
- 查询：`GetPointer` / `GetSize` / `query`（`MemoryInfo`）/ `GetStatus`（`MemoryStatus`）/ `PageSize` / `AllocationGranularity`；修改：`protect`（返回旧保护值）、`lock` / `unlock`。
- `protect` / `lock` / `unlock` 只适用于虚拟内存分配，堆块返回 87；size 为 0 返回 87；无效/错 kind 返回 6。

---

## 网络 API（`winpp::net`）

```cpp
auto listener = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                      winpp::net::SocketType::stream,
                                      winpp::net::Protocol::tcp);
winpp::net::SetSocketReuseAddress(listener.value(), true);
winpp::net::BindSocket(listener.value(), "127.0.0.1", 0);
winpp::net::ListenSocket(listener.value(), 1);
auto local = winpp::net::GetSocketLocalEndpoint(listener.value()); // Endpoint
auto port = winpp::net::EndpointPort(local.value());

auto client = winpp::net::OpenSocket(winpp::net::AddressFamily::inet,
                                    winpp::net::SocketType::stream,
                                    winpp::net::Protocol::tcp);
winpp::net::ConnectSocket(client.value(), "127.0.0.1", port);
auto server = winpp::net::AcceptSocket(listener.value());
winpp::net::SendAllSocket(client.value(), "hello", 5);
char buf[16];
auto n = winpp::net::ReceiveSocket(server.value(), buf, sizeof(buf));
```

- 句柄：`HandleKind::socket` + `InternalSocketHandle`（拥有 `SOCKET`，最后释放自动 `closesocket`）；`WinsockState` 引用计数自动 `WSAStartup(2.2)` / `WSACleanup`，无需手动初始化；错误码用 `WSAGetLastError()`。
- 创建/连接：`OpenSocket(family, type, protocol)`、`BindSocket(sock, host, port)` / `BindSocket(sock, endpoint)`、`ListenSocket`、`AcceptSocket`、`ConnectSocket(sock, host, port)` / `ConnectSocket(sock, endpoint)`。
- 收发：`SendSocket`、`SendAllSocket`、`ReceiveSocket`、`SendToSocket`、`ReceiveFromSocket`、`ShutdownSocket`。
- 选项/查询：`SetSocketOption`、`GetSocketOption`、`SetSocketTimeout`、`SetSocketNonBlocking`、`SetSocketReuseAddress`、`SetSocketNoDelay`、`GetSocketLocalEndpoint`、`GetSocketPeerEndpoint`、`SocketGetNative`。
- DNS/端点：`ResolveHost(host, port, family, type)` → `result<vector<Endpoint>>`；`EndpointFamily`、`EndpointPort`、`EndpointHost`；空 host / 无效端点 / 空缓冲区等参数返回 87，无效或错 kind handle 返回 6。
- 分发需链接 `ws2_32`（MinGW `-lws2_32` / MSVC `ws2_32.lib`）；RedPanda autolink 条目与安装器已加入。
- 说明：当前提供 Winsock TCP/UDP 常用能力，不含 WinHTTP/WinINet、IOCP/Overlapped 封装、TLS、IPv6 特定扩展或异步取消。

---

## 安全令牌（`winpp::sys`）

```cpp
auto token = winpp::sys::TokenOpenProcess(TOKEN_QUERY | TOKEN_DUPLICATE | TOKEN_ADJUST_PRIVILEGES);
if (token) {
    auto elevated = winpp::sys::TokenElevated(token.value()); // result<bool>
    auto sid = winpp::sys::TokenUserSid(token.value());       // 当前用户 SID 字符串
    auto luid = winpp::sys::TokenPrivilegeValue("SeDebugPrivilege");
    auto hasDebug = winpp::sys::TokenHasPrivilege(token.value(), "SeDebugPrivilege");
}

// 复制模拟令牌并临时模拟身份
auto dup = winpp::sys::TokenDuplicate(token.value(), TOKEN_ALL_ACCESS,
    winpp::sys::TokenType::impersonation,
    winpp::sys::ImpersonationLevel::impersonation);
if (dup && winpp::sys::TokenImpersonate(dup.value()))
    winpp::sys::TokenRevertToSelf();
```

- 句柄 `HandleKind::token` + `InternalTokenHandle`（拥有 `HANDLE`，最后释放时 `CloseHandle`）。
- 打开：`TokenOpenProcess(access = TOKEN_QUERY)`（当前进程）、`TokenOpenProcess(processHandle, access)`、`TokenOpenThread(access = TOKEN_QUERY, openAsSelf = false)`；`TokenDuplicate(token, desiredAccess = TOKEN_ALL_ACCESS, TokenType, ImpersonationLevel)`。
- 查询：`TokenQuery(token, infoClass)` 返回原始 `TOKEN_INFORMATION_CLASS` 缓冲（自动两段缓冲，兼容 `ERROR_BAD_LENGTH`）；`TokenElevated`、`TokenUserSid`、`TokenGetNative`。
- 权限：`TokenPrivilegeValue(name)`、`TokenSetPrivilege(token, name, enable = true)`、`TokenHasPrivilege(token, name)`（返回当前是否 ENABLED）；`AdjustTokenPrivileges` 的 `ERROR_NOT_ALL_ASSIGNED` 映射为错误码 1300。
- 模拟：`TokenImpersonate(token)`（`ImpersonateLoggedOnUser`）、`TokenRevertToSelf()`。
- 参数错误：空权限名返回 87；无效/错 kind handle 返回 6；`TokenOpenThread` 无线程模拟令牌时返回 `ERROR_NO_TOKEN` 1008。

---

## 统一 Handle 机制

所有长生命周期资源统一用 `winpp::handle`（别名 `winpp::Handle`）标识，不再由调用方持有具体对象：

```cpp
struct handle {
    unsigned long long HandleID;   // 表内唯一编号（0 为无效）
    HandleKind         kind;       // 资源类别（file / process / registry / window / ...）
};
```

- **不暴露业务方法**：句柄本身没有读取、绘制、控制等方法；操作由各命名空间自由函数完成，例如 `winpp::fs::ReadText(h)`、`winpp::ui::SetTitle(h, ...)`、`winpp::gdi::TextOut(h, ...)`。
- **内部句柄表**：真实资源对象存放在类型擦除的 `InternalXXHandle` 中（`InternalFileHandle` / `InternalProcessHandle` / `InternalRegistryHandle` / `InternalWindowHandle` / `InternalButtonHandle` / `InternalEditHandle` / `InternalListBoxHandle` / `InternalTrayIconHandle` / `InternalDcHandle` / `InternalPenHandle` / `InternalBrushHandle` / `InternalFontHandle` / `InternalBackBufferHandle` / `InternalServiceHandle` / `InternalServiceManagerHandle` / `InternalConsoleHandle` / `InternalModuleHandle` / `InternalMemoryHandle` / `InternalSocketHandle` / `InternalTokenHandle`），由 `HandleID` 定位表项。
- **类型核对**：`Handle.kind` 指明类别，查表时同时核对句柄的 `kind` 与表项的真实 `kind`，错类型/过期句柄返回 `ERROR_INVALID_HANDLE` 类错误（错误码 6）。
- **RAII 与拷贝**：`handle` 的拷贝共享同一资源（引用计数 +1），最后一个副本析构时自动释放资源并把槽位放回复用池；可用 `winpp::close(h)` 提前放弃当前引用，用 `winpp::IsValid(h)` 检查有效性。
- **复用池与唯一 ID**：内部表按 `HandleKind` 维护空闲槽位池；`HandleID` 高 32 位为 generation、低 32 位为槽位下标+1。槽位复用会递增 generation，保证所有存活 handle 的 ID 唯一，旧 handle 不会误指向新资源。
- **当前支持类别**：`HandleKind` 枚举包含 file、process、thread、registry、window、button、edit、list_box、tray_icon、device_context、pen、brush、font、back_buffer、module、service、service_manager、console、memory、socket、token，并预留 event、mutex、semaphore。
- **工厂统一返回 `result<handle>`**：`fs::open`、`sys::process::spawn`、`sys::key::open/create`、`ui::window::create`、`ui::button::create`、`ui::edit::create`、`ui::ListBox::create`、`ui::TrayIcon::create`、`gdi::DeviceContext::FromWindow/CreateCompatible/borrow`、`gdi::BackBuffer::create`、`gdi::MakePen/MakeSolidBrush/MakeFont` 等。
- **原生句柄逃生通道**：`fs::GetNative(h)`、`sys::GetNative(h)`（进程）、`sys::GetKeyNative(h)`、`ui::GetNative(h)`、`gdi::GetDc(h)`、`gdi::GetObject(h)`。
- COM 的 `com::ComPtr<T>` 是带类型的引用计数智能指针，不属于资源句柄表；接口保持不变。

---

## 安装（静态库分发）

### 方式一：图形化安装器（推荐）

解压 `WinAPI++-1.0.0-win64.zip`，双击 **`WinAPPSetup.exe`**。

- 原生可执行文件（NativeAOT 编译，**不依赖 .NET 运行时**）
- 自动检测 Visual Studio / Dev-C++ / RedPanda-C++
- 一键安装并在 `examples` 下生成可直接打开的示例项目

命令行同样可用（适合脚本或静默部署）：

```bat
WinAPPSetup.exe                         :: 启动图形界面
WinAPPSetup.exe --silent                :: 静默安装到默认目录
WinAPPSetup.exe --dir "D:\WinAPI++"     :: 指定安装目录
WinAPPSetup.exe --no-env                :: 不设置 WINPP_HOME
WinAPPSetup.exe --force                 :: 覆盖已存在目录
WinAPPSetup.exe --help                  :: 查看帮助
```

退出码：`0` 成功，`1` 安装失败，`2` 参数错误。

安装内容：

| 位置 | 说明 |
| --- | --- |
| `%LOCALAPPDATA%\WinAPI++\include` | 头文件 |
| `%LOCALAPPDATA%\WinAPI++\lib\mingw-ucrt-x64` | MinGW 静态库 |
| `%LOCALAPPDATA%\WinAPI++\lib\msvc-x64` | MSVC 静态库 |
| `%LOCALAPPDATA%\WinAPI++\examples` | 生成好的 `.dev` / `.vcxproj` 示例项目 |
| `WINPP_HOME`（用户环境变量） | 指向安装目录 |

#### 单文件编译（IDE 注入，类 EGE）

安装时勾选「注入到 IDE」，安装器会：

1. 把 `winpp/` 头文件与 `WinAPIplus.h` 复制到 **RedPanda-C++ 的 MinGW include 目录**（`mingw64/include/winpp`、`mingw64/include/WinAPIplus.h`）
2. 向 RedPanda 的 `autolink.json` 追加/更新两条链接规则（`winpp/winpp.hpp` 与 `WinAPIplus.h`），自动链接 `-luser32 -lgdi32 -lshell32 -ladvapi32 -lole32 -loleaut32 -luuid -lws2_32`

之后在 IDE 里**新建一个 `.cpp` 直接编译**，不用建项目：

```cpp
#include <winpp/winpp.hpp>

int main() {
    winpp::ui::WindowOptions opts;
    opts.title = "单文件测试";
    auto w = winpp::ui::window::create(opts);
    if (!w) return 1;
    winpp::ui::show(w.value());
    auto r = winpp::ui::run(w.value());
    return r ? r.value() : 1;
}
```

> **原理**：既不指定 `WINPP_HEADER_ONLY` 也不指定 `WINPP_STATIC`/`WINPP_USE_SHARED` 时，`export.hpp` 会自动判定为 **header-only**，所有实现内联编译，因此单文件无需链接预编译库，也避免不同标准下 `StringView` 的 ABI 差异。

**手动放入默认 include 的情况**：若已把 `include/winpp` 与 `WinAPIplus.h` 放进 RedPanda 的 `mingw64/include`，运行

```bash
python scripts/setup_redpanda_autolink.py
```

即可写入同样的自动链接规则（写入 `%APPDATA%\RedPandaIDE\autolink.json`，修改前自动备份）；若 RedPanda 正在运行，重启后再编译以便重新加载。

**注入的两个前提**：

| 前提 | 说明 |
| --- | --- |
| 管理员权限 | 写入 RedPanda 安装目录的 `mingw64\include`（本机为 `D:\Program Files\RedPanda-Cpp\mingw64\include`）需要 |
| 关闭 RedPanda-C++ | `autolink.json` 会被 IDE 独占锁定，运行中无法写入 |

关闭 IDE 并以管理员身份运行安装器即可完成注入。

### 方式二：源码构建静态库

```bash
# MinGW
bash scripts/build_static_mingw.sh        # -> dist/lib/mingw-ucrt-x64/libwinpp.a

# MSVC
cmd /c scripts\build_static_msvc.bat      # -> dist/lib/msvc-x64/winpp.lib

# 打包成 zip
bash scripts/package.sh                   # -> dist/WinAPI++-1.0.0-win64.zip
```

### 方式三：单文件头（独立拷贝）

根目录的 `WinAPIplus.h` 是完整功能单文件版：全部公共头与 `detail/*.inl` 已合并，强制 header-only，不依赖项目本体，拷到任意目录即可编译。

```cpp
#include "WinAPIplus.h"

int main() {
    auto r = winpp::Ok(42);
    return r.value() == 42 ? 0 : 1;
}
```

MinGW 编译示例：

```bash
g++ -std=c++17 main.cpp -o main.exe -luser32 -lgdi32 -lshell32 -ladvapi32 -lole32 -lws2_32
```

MSVC 编译示例：

```bat
cl /std:c++17 /utf-8 /EHsc main.cpp user32.lib gdi32.lib shell32.lib advapi32.lib ole32.lib ws2_32.lib
```

- 支持标准：MinGW-w64 下 C++11 / C++17 / C++23；MSVC 下 C++17
- 单文件版是 header-only：**不要**定义 `WINPP_STATIC` / `WINPP_BUILD_SHARED` / `WINPP_USE_SHARED`
- 与完整库同源；修改头文件后重新生成：`python scripts/gen_single_header.py`
- `scripts/package.sh` 打包时会把 `WinAPIplus.h` 复制到分发包根目录
- RedPanda-C++ 中运行 `python scripts/setup_redpanda_autolink.py` 配置自动链接后，编译可省略上面的 `-l...` 系统库参数

### 便携包（单文件头 + 文档）

只带单文件头和文档的离线包，不包含源码树、静态库和安装器：

```bash
bash scripts/package_portable.sh   # -> dist/WinAPI++-1.0.0-portable.zip
```

便携包内容：`WinAPIplus.h`、`README.md`、`LICENSE`、`docs/API.md`、`docs/APIExamples.md`、`docs/examples/*.cpp`、`api_Interface.md`、`Plan0.md`。包内示例已改为 `#include "WinAPIplus.h"` 并适配 `-I .`，解压后在包根目录即可直接编译；`scripts/package.sh` 打包完整分发版时也会顺带生成便携包。

### 在自己的项目里使用静态库

| 配置项 | 值 |
| --- | --- |
| 包含目录 | `<安装目录>\include` |
| 库目录 | `<安装目录>\lib\msvc-x64`（MSVC）或 `<安装目录>\lib\mingw-ucrt-x64`（MinGW） |
| 链接库 | `winpp.lib` / `libwinpp.a` + `user32 gdi32 shell32 advapi32 ole32` |
| 宏定义 | `WIN32_LEAN_AND_MEAN` `NOMINMAX` `UNICODE` `_UNICODE` `_WIN32_WINNT=0x0A00` |

> MSVC 用户注意：库是用 `/MD` 构建的，项目也要用 `/MD`（默认即是），否则会报 `LNK2038` CRT 不匹配。
> 源文件若含中文，记得加 `/utf-8`。

### CMake 用户

```cmake
find_package(WinAPI++ CONFIG REQUIRED)
target_link_libraries(app PRIVATE WinAPI++::winpp)
```

---

## 快速开始

```cpp
#include <winpp/winpp.hpp>

int main() {
    // 结果与错误
    auto r = winpp::Ok(42);
    if (r) {
        std::printf("%d\n", r.value());
    }

    // 链式调用
    auto text = winpp::Ok(21).map([](int v) { return std::to_string(v * 2); });

    // 文件：open 返回 result<handle>，操作走 fs 命名空间自由函数
    auto f = winpp::fs::open("config.txt", winpp::fs::access::read);
    if (f) {
        auto content = winpp::fs::ReadText(f.value());
        if (content) std::printf("%s", content.value().c_str());
    }

    // 进程
    winpp::sys::ProcessOptions opts;
    opts.command_line = "cmd /c echo hello";
    opts.capture_stdout = true;
    auto out = winpp::sys::run(opts);
    if (out) std::printf("%s", out.value().out.c_str());
}
```

三种形态的用法完全一致，区别只在构建时怎么链接：

```cmake
# header-only
target_link_libraries(app PRIVATE WinAPI++::winpp)

# 静态库
# 构建时 -DWINPP_LIBRARY_TYPE=static

# 动态库
# 构建时 -DWINPP_LIBRARY_TYPE=shared（会自动带上 WINPP_USE_SHARED）
```

---

## 构建

### CMake（推荐，需 CMake ≥ 3.24）

```bash
cmake -S . -B build -G Ninja \
      -DCMAKE_CXX_COMPILER=g++ \
      -DWINPP_LIBRARY_TYPE=static
cmake --build build
ctest --test-dir build --output-on-failure
```

选项：

| 选项 | 默认 | 说明 |
| --- | --- | --- |
| `WINPP_LIBRARY_TYPE` | `static` | `header-only` / `static` / `shared` |
| `WINPP_BUILD_TESTS` | `ON` | 构建单元测试 |
| `WINPP_BUILD_EXAMPLES` | `ON` | 构建示例 |
| `WINPP_THROW_ON_ERROR` | `OFF` | 错误改为抛异常 |

### 本机验证脚本（CMake 不可用时的替代）

```bash
# MinGW：三标准 × 三形态，共 9 组
bash scripts/build_matrix.sh

# MSVC：C++17 × 三形态，共 3 组
cmd /c scripts\build_msvc.bat
```

两个脚本都会实际运行测试程序，而不只是编译。

---

## 开发者环境

本机开发约定（2026-12-06 更新）：

| 工具 | 版本 / 路径 | 用途 |
| --- | --- | --- |
| PowerShell | 7.6.10（`pwsh`） | 所有脚本；**禁用 Windows PowerShell 5.1** |
| GitHub CLI | 2.106.1（`gh`） | 仓库操作 / PR / Release / API |
| CMake | 4.5+ | 构建 |
| MinGW-w64 | GCC 15.3（RedPanda 自带） | MinGW 构建 |
| MSVC | 14.52（VS 2026 自带） | MSVC 构建 |

**GitHub 认证**

```powershell
gh auth login            # 本机已登录 God-Forge
gh auth setup-git        # 让 git 复用 gh 凭据
```

**网络**：本机用 **Steam++ 加速 GitHub**——hosts 中 GitHub 域名指向 `127.0.0.1`，加速器监听 `0.0.0.0:443`。运行 `gh` / `git` 前确认 Steam++ 正在运行。WSL 可执行 `bash scripts/wsl-github.sh`，让 WSL 经 Windows host 访问 GitHub。

---

## 已知限制

- `sys::run` 捕获的 stdout/stderr 按**原始字节**返回，不做代码页转换。cmd 内置命令（如 `echo`）输出的是 OEM 代码页，中文环境下直接按 UTF-8 打印会乱码；需要时请自行用 `MultiByteToWideChar(CP_OEMCP, ...)` 转换。
- `sys::process::spawn` 暂不支持捕获输出（`capture_*` 仅对 `run` 生效）；`run` 支持 `timeout_ms` 超时终止，但暂不支持 stdin 输入与取消令牌。
- 进程捕获时仍使用 `bInheritHandles=TRUE` 继承管道写端，尚未使用 `PROC_THREAD_ATTRIBUTE_HANDLE_LIST` 做句柄白名单；不捕获输出时 `bInheritHandles=FALSE`。
- `winpp::String` 的堆分配（构造/扩容/append 等）在内存不足时可能抛出 `std::bad_alloc`（与 `std::string` 相同）；业务错误仍通过 `result<T>` 返回。其余接口不做业务异常抛出。
- 进程 `run` 的超时为粗粒度等待结束；没有超时后的部分输出保证（超时返回错误，已收集的输出包含在内部 `ProcessResult` 但不会返回给调用方）。
- Windows 服务目前只封装管理侧 API（SCM/Service 生命周期与配置查询），服务程序入口 `StartServiceCtrlDispatcher` / `RegisterServiceCtrlHandler` / `SetServiceStatus` 尚未封装。
- IO 流异步任务不支持取消/超时终止；控制台阻塞读会占用线程池线程直到输入/EOF；`ReadAll`/`ReadAllAsync` 读控制台需要 EOF（Ctrl+Z）；同一文件句柄同时挂一个 In 流和一个 Out 流时两者之间不保证串行顺序。
- 模块加载：`ModuleOpen`/`ModuleMain` 是非拥有句柄，不负责保持外部模块加载状态；`ModulePath` 最多处理 32768 宽字符路径；未封装延迟加载、模块枚举、资源/版本信息。
- 内存管理：`protect`/`lock`/`unlock` 仅支持 `VirtualAlloc` 区域，堆块只支持读写/查询；未封装 `VirtualAlloc2`、内存映射文件、跨进程内存读写和堆句柄创建。
- 网络：仅封装 Winsock TCP/UDP 常用同步/阻塞与非阻塞切换；未封装 Overlapped/IOCP 异步、WinHTTP/WinInet、TLS/证书、IPv6 双栈高级选项、多播/广播专门辅助；WSA 错误码消息可能依赖系统消息表。
- 令牌：未封装 SID/组枚举的类型化结构、CreateRestrictedToken、LogonUser/CreateProcessAsUser、安全描述符/ACL 等；`TokenHasPrivilege` 返回当前 ENABLED 状态；受限令牌环境中系统可能允许禁用权限但拒绝再启用（原始 AdjustTokenPrivileges 亦如此）。
- 旧具体类（`fs::file`、`sys::key`、`sys::process`、`ui::window`、`ui::control` 等）仍作为内部实现保留并公开在头文件中，与统一 Handle 自由函数为双轨；新代码应优先使用 Handle API。

---

## 已知环境问题（本机，非项目缺陷）

1. **CMake 在受限沙箱下会在 `configure` 阶段崩溃**（access Violation，最小空项目也复现）。放宽到完整权限后一切正常——这是运行环境限制，不是 CMake 或本项目的问题，在普通终端里直接跑即可。
2. **VS2026 的 `vcvars64.bat` 报「文件名、目录名或卷标语法不正确」**，导致 `cl` 不在 PATH。`scripts/build_msvc.bat` 已改为手动设置 `PATH/INCLUDE/LIB` 绕过。
3. **doctest 未能下载**（网络凭据问题），`third_party/winpp_test.h` 是自研极简测试框架，宏名对齐 doctest，联网后可直接替换。

---

## 目录结构

```
WinAPIplus.h             单文件完整版（自动生成，header-only）
include/winpp/
├── winpp.hpp            总入口
├── compat/              标准兼容层（config / shims / export）
├── core/                error / result / check / handle / string / traits
├── fs/                  file / path
├── ui/                  window / controls / tray / ops（Handle 操作）
├── gdi/                 dc / objects（Handle 操作）
├── sys/                 process
└── detail/              *.inl 唯一实现源
src/                     库模式编译单元（含 handle_table.cpp）
tests/                   单元测试（105 用例 / 871 断言）
scripts/                 本机构建验证脚本、单文件头生成、打包与自动链接配置
docs/                    API 参考（API.md：逐函数参数 / 返回值 / 作用 / 位置）
third_party/             测试框架
```

---

## 设计要点

- **兼容层**：公共 API 只写 `winpp::String` / `winpp::StringView` / `winpp::span` / `winpp::result<T>`；`StringView` / `span` 在 C++17+ 别名到标准库，C++11 用自研垫片，签名在三个标准下逐字相同。
- **一份实现、两种用法**：实现写在 `detail/*.inl`，header-only 时以 `inline` 贴进头文件，库模式时由 `src/*.cpp` 包含产生唯一符号。
- **逃生通道**：通过命名空间 `GetNative` / `GetDc` / `GetObject` 取回原始 Win32 句柄（内部 `BasicHandle<Traits>` 仍可作底层轻量 RAII 使用）。
- **不抛异常**：所有可失败操作返回 `result<T>`，`error::message()` 延迟格式化。

---

## 许可

待定。
