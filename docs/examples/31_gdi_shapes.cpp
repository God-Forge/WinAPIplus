// 31 · gdi：内存 DC + BackBuffer 离屏形状/文本绘制（第二份 GDI 示例）
//
// 编译（MinGW）：
//   g++ -std=c++17 -I include docs/examples/31_gdi_shapes.cpp -o build/31_gdi_shapes.exe -luser32 -lgdi32
#include <winpp/winpp.hpp>

#include <cstdio>

int main() {
    auto screen = winpp::gdi::DeviceContext::FromWindow(nullptr);
    if (!screen) {
        std::printf("screen DC failed\n");
        return 0;
    }
    auto sdc = winpp::gdi::GetDc(screen.value());
    if (!sdc) return 0;
    auto mem = winpp::gdi::DeviceContext::CreateCompatible(sdc.value());
    if (!mem) return 0;
    auto back = winpp::gdi::BackBuffer::create(mem.value(), 220, 140);
    if (!back) return 0;
    auto backDc = winpp::gdi::GetDc(back.value());
    if (!backDc) return 0;
    auto draw = winpp::gdi::DeviceContext::borrow(backDc.value());
    if (!draw) return 0;

    auto bg = winpp::gdi::MakeSolidBrush(RGB(245, 248, 255));
    auto accent = winpp::gdi::MakePen(RGB(220, 60, 60), 3);
    auto brush = winpp::gdi::MakeSolidBrush(RGB(200, 220, 255));
    auto font = winpp::gdi::MakeFont("Segoe UI", 16);
    if (bg && accent && brush && font) {
        RECT full = {0, 0, 220, 140};
        RECT box = {20, 20, 120, 80};
        (void)winpp::gdi::FillRect(draw.value(), full, bg.value());
        (void)winpp::gdi::FillRect(draw.value(), box, brush.value());
        {
            winpp::gdi::ObjectSelector sel(draw.value(), accent.value());
            (void)winpp::gdi::DrawRectangle(draw.value(), box);
            (void)winpp::gdi::DrawLine(draw.value(), 0, 0, 220, 140);
            (void)winpp::gdi::DrawEllipse(draw.value(), box);
        }
        {
            winpp::gdi::ObjectSelector sel(draw.value(), font.value());
            (void)winpp::gdi::SetBkMode(draw.value(), TRANSPARENT);
            (void)winpp::gdi::SetTextColor(draw.value(), RGB(20, 20, 20));
            (void)winpp::gdi::TextOut(draw.value(), 20, 95, "WinAPI++ GDI");
        }
        auto fl = winpp::gdi::flush(back.value(), 0, 0);
        std::printf("offscreen gdi draw/flush ok=%d\n", fl ? 1 : 0);
    }
    return 0;
}
