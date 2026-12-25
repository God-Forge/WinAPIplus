// 16 · sys：本地/UTC 时间、时间戳与格式（时间专用示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/16_sys_time_format.cpp -o build/16_sys_time_format.exe
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    const winpp::sys::SystemTime local = winpp::sys::NowLocal();
    const winpp::sys::SystemTime utc = winpp::sys::NowUtc();

    std::printf("local: %s\n", winpp::sys::FormatTime(local).c_str());
    std::printf("utc:   %s\n", winpp::sys::FormatTime(utc).c_str());
    std::printf("unix millis=%llu\n", winpp::sys::NowUnixMillis());
    std::printf("local fields: %04u-%02u-%02u %02u:%02u:%02u.%03u\n",
                (unsigned)local.year, (unsigned)local.month, (unsigned)local.day,
                (unsigned)local.hour, (unsigned)local.minute, (unsigned)local.second,
                (unsigned)local.millisecond);
    return 0;
}
