#!/usr/bin/env bash
# 生成便携包：单文件头 + 文档 + 示例（不含源码树、静态库、安装器）
set -eu

VERSION="${VERSION:-1.0.0}"
NAME="WinAPI++-${VERSION}-portable"

cd "$(dirname "$0")/.."

# 有 python 时重新生成单文件头，保证与源码同步
if command -v python >/dev/null 2>&1; then
    python scripts/gen_single_header.py >/dev/null
elif command -v python3 >/dev/null 2>&1; then
    python3 scripts/gen_single_header.py >/dev/null
fi

if [ ! -f WinAPIplus.h ]; then
    echo "错误：未找到 WinAPIplus.h" >&2
    exit 1
fi

OUT="dist/${NAME}"
rm -rf "$OUT"
mkdir -p "$OUT/docs/examples"

echo "复制单文件头与许可"
cp WinAPIplus.h "$OUT/"
cp LICENSE "$OUT/"

echo "复制文档与示例"
cp docs/API.md docs/APIExamples.md "$OUT/docs/"
cp docs/examples/*.cpp "$OUT/docs/examples/"
cp api_Interface.md Plan0.md "$OUT/"

# 便携包内示例与文档改为单文件头写法（不改动仓库源文件）
sed -i 's|#include <winpp/winpp.hpp>|#include "WinAPIplus.h"|g; s|-I include|-I .|g' \
    "$OUT/docs/examples/"*.cpp "$OUT/docs/API.md" "$OUT/docs/APIExamples.md" \
    "$OUT/api_Interface.md"
sed -i 's|包含目录指向 `include/`|包含目录指向 `WinAPIplus.h` 所在目录（便携包根目录）|g' \
    "$OUT/docs/APIExamples.md"
sed -i 's|`include/winpp/compat/export.hpp`|`WinAPIplus.h`|g' \
    "$OUT/docs/APIExamples.md"

# 精确替换示例文档中的 header-only 说明（避免 sed 中文匹配问题）
if command -v python >/dev/null 2>&1; then
PYBIN=python
elif command -v python3 >/dev/null 2>&1; then
PYBIN=python3
else
PYBIN=
fi
if [ -n "$PYBIN" ]; then
    "$PYBIN" - "$OUT/docs/APIExamples.md" <<'PY'
import sys
p = sys.argv[1]
t = open(p, encoding="utf-8").read()
t = t.replace(
    "未显式定义分发宏时，`WinAPIplus.h` 会自动判定为 **header-only**",
    "便携包中的 `WinAPIplus.h` 已强制 **header-only**",
)
open(p, "w", encoding="utf-8", newline="").write(t)
PY
fi

cat > "$OUT/README.md" <<'EOF'
# WinAPI++ 便携包

本包自带**单文件头** `WinAPIplus.h` 与配套文档，不依赖项目源码树、静态库或安装器，拷贝到任意目录即可编译使用。

## 快速开始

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

## 说明

- 支持标准：MinGW-w64 下 C++11 / C++17 / C++23；MSVC 下 C++17。
- 单文件版是 header-only：**不要**定义 `WINPP_STATIC` / `WINPP_BUILD_SHARED` / `WINPP_USE_SHARED`。
- 功能与完整库一致：核心类型、文件、进程、注册表、环境变量、时间、界面、GDI、剪贴板、COM。

## 文档

| 文档 | 内容 |
| --- | --- |
| [docs/API.md](docs/API.md) | 逐函数参考（参数 / 返回值 / 作用 / 源码位置） |
| [docs/APIExamples.md](docs/APIExamples.md) | 12 个可编译示例索引与编译命令 |
| [docs/examples/](docs/examples/) | 示例源码（已改为包含 `WinAPIplus.h`，可直接编译） |
| [api_Interface.md](api_Interface.md) | 按主题的 API 综述 |
| [Plan0.md](Plan0.md) | 设计文档 |
| [LICENSE](LICENSE) | GPL-3.0 许可 |
EOF

echo "打包 zip"
cd dist
rm -f "${NAME}.zip"
if command -v 7z >/dev/null 2>&1; then
    7z a -tzip "${NAME}.zip" "$NAME" >/dev/null
elif command -v zip >/dev/null 2>&1; then
    zip -rq "${NAME}.zip" "$NAME"
elif command -v pwsh >/dev/null 2>&1; then
    pwsh -NoProfile -Command "Compress-Archive -Path '$NAME' -DestinationPath '${NAME}.zip' -Force" >/dev/null
else
    echo "警告：未找到 7z / zip / pwsh，仅生成目录 $OUT"
    exit 0
fi

echo "完成：dist/${NAME}.zip"
ls -lh "${NAME}.zip"
