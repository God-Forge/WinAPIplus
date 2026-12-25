"""为 RedPanda-C++ 配置 WinAPI++ 自动链接条目。

向 %APPDATA%\\RedPandaIDE\\autolink.json 追加/更新 winpp/winpp.hpp 与
WinAPIplus.h 两个条目，链接所需的全部 Win32 系统库。仅修改用户配置，
不影响 RedPanda 系统目录。修改前会自动在文件旁备份。

用法：
  python scripts/setup_redpanda_autolink.py           # 更新（必要时备份）
  python scripts/setup_redpanda_autolink.py --check   # 只检查是否为最新，不写入
"""
import json
import os
import shutil
import sys
import time

LINKS = "-luser32 -lgdi32 -lshell32 -ladvapi32 -lole32 -loleaut32 -luuid -lws2_32"
HEADERS = ["winpp/winpp.hpp", "WinAPIplus.h"]


def default_path():
    appdata = os.environ.get("APPDATA") or os.path.expandvars("%APPDATA%")
    return os.path.join(appdata, "RedPandaIDE", "autolink.json")


def ensure_entries(path, check_only=False):
    if not os.path.isfile(path):
        print(f"未找到 autolink.json：{path}")
        return 2

    with open(path, encoding="utf-8-sig") as f:
        entries = json.load(f)
    if not isinstance(entries, list):
        print("autolink.json 顶层不是数组")
        return 2

    before = json.dumps(entries, ensure_ascii=False, sort_keys=True)
    changed = False

    for header in HEADERS:
        item = next((e for e in entries if isinstance(e, dict) and e.get("header") == header), None)
        if item is None:
            entries.append({"header": header, "links": LINKS})
            changed = True
            print(f"[+] 添加条目：{header}")
        elif item.get("links") != LINKS:
            item["links"] = LINKS
            changed = True
            print(f"[~] 更新条目：{header}")

    after = json.dumps(entries, ensure_ascii=False, sort_keys=True)

    if not changed and before == after:
        print("autolink.json 已是最新（winpp/winpp.hpp 与 WinAPIplus.h）")
        return 0

    if check_only:
        print("需要更新 autolink.json（使用不带 --check 的命令写入）")
        return 1

    bak = f"{path}.bak-{time.strftime('%Y%m%d-%H%M%S')}"
    shutil.copy2(path, bak)
    print(f"已备份：{bak}")

    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        json.dump(entries, f, ensure_ascii=False, indent=4)
        f.write("\n")
    os.replace(tmp, path)
    print(f"已写入：{path}")
    print(f"自动链接库：{LINKS}")
    return 0


def main():
    args = sys.argv[1:]
    check_only = "--check" in args
    path = default_path()
    for i, a in enumerate(args):
        if a == "--file" and i + 1 < len(args):
            path = args[i + 1]
    return ensure_entries(path, check_only=check_only)


if __name__ == "__main__":
    sys.exit(main())
