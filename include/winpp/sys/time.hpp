// WinAPI++ 时间
#pragma once

#include <winpp/compat/config.hpp>
#include <winpp/compat/export.hpp>
#include <winpp/compat/shims.hpp>
#include <winpp/core/string.hpp>

#include <string>

namespace winpp {
namespace sys {

struct SystemTime {
    unsigned short year;
    unsigned short month;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned short millisecond;
};

WINPP_NODISCARD WINPP_API SystemTime NowLocal();
WINPP_NODISCARD WINPP_API SystemTime NowUtc();

// Unix 毫秒时间戳（1970-01-01 起）
WINPP_NODISCARD WINPP_API unsigned long long NowUnixMillis();

// 格式化为 "YYYY-MM-DD HH:MM:SS"
WINPP_NODISCARD WINPP_API String FormatTime(const SystemTime& t);

}  // namespace sys
}  // namespace winpp

#if defined(WINPP_HEADER_ONLY)
#  include <winpp/detail/time.inl>
#endif
