"""生成 WinAPI++ 单文件头 WinAPIplus.h

把 include/winpp 下所有头文件和 detail/*.inl 递归展开合并成一个独立头文件，
强制 header-only 模式，方便不携带项目本体直接编译与异地拷贝。

用法：python scripts/gen_single_header.py [输出路径]
默认输出：项目根目录 WinAPIplus.h
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INCLUDE_DIR = os.path.join(ROOT, "include")
ENTRY = "winpp/winpp.hpp"

INTERNAL_INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]winpp/([^>"]+)[>"]')


def read_lines(rel_path):
    full = os.path.join(INCLUDE_DIR, rel_path.replace("/", os.sep))
    with open(full, encoding="utf-8") as f:
        return f.readlines()


def expand(rel_path, included, out):
    """递归展开 rel_path，已包含的文件跳过。"""
    if rel_path in included:
        return
    included.add(rel_path)

    out.append("\n// ============================================================\n")
    out.append(f"// 来源: include/{rel_path}\n")
    out.append("// ============================================================\n")

    for line in read_lines(rel_path):
        stripped = line.strip()
        if stripped == "#pragma once":
            continue

        m = INTERNAL_INCLUDE.match(line)
        if m:
            expand("winpp/" + m.group(1), included, out)
            continue

        out.append(line)


def main():
    out_path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "WinAPIplus.h")

    out = []
    out.append("""// ============================================================
// WinAPI++ 单文件版（完整功能，header-only）
//
// 由 scripts/gen_single_header.py 自动生成，请勿手工修改。
// 用法：在源文件中 #include "WinAPIplus.h" 即可，无需项目本体。
// 本文件已强制 header-only，请勿同时定义 WINPP_STATIC /
// WINPP_BUILD_SHARED / WINPP_USE_SHARED。
// ============================================================
#pragma once

#ifndef WINPP_HEADER_ONLY
#  define WINPP_HEADER_ONLY 1
#endif
""")

    included = set()
    expand(ENTRY, included, out)

    text = "".join(out)
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)

    print(f"已生成：{out_path}")
    print(f"共展开 {len(included)} 个内部文件")


if __name__ == "__main__":
    main()
