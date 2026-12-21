// spin_donut.cpp - 经典 3D 旋转甜甜圈（软件光栅化 + z-buffer，无第三方库）
// 纯 ASCII 输出到 Windows 控制台，关闭窗口即可停止。
#include <cmath>
#include <cstdio>
#include <cstring>
#include <windows.h>

int main() {
    const int W = 80, H = 28;
    char out[W * H];
    float zbuf[W * H];
    const char* shades = ".,-~:;=!*#$@";

    SetConsoleOutputCP(CP_UTF8);
    CONSOLE_CURSOR_INFO ci{ 1, FALSE };
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleCursorInfo(hOut, &ci);

    float A = 0.0f, B = 0.0f;
    for (;;) {
        std::memset(out, ' ', sizeof(out));
        std::memset(zbuf, 0, sizeof(zbuf));

        const float sinA = std::sin(A), cosA = std::cos(A);
        const float sinB = std::sin(B), cosB = std::cos(B);

        for (float theta = 0; theta < 6.2831853f; theta += 0.07f) {
            const float cost = std::cos(theta), sint = std::sin(theta);
            for (float phi = 0; phi < 6.2831853f; phi += 0.02f) {
                const float cosp = std::cos(phi), sinp = std::sin(phi);

                // 环面参数方程（主半径 2，管半径 1）
                const float circlex = 2.0f + cost * cosp;
                const float circley = sint * cosp;
                const float circlez = sinp;

                // 绕 X 轴旋转 A，再绕 Z 轴旋转 B
                const float x1 = circlex * cosA - circlez * sinA;
                const float z1 = circlex * sinA + circlez * cosA;
                const float x2 = circley * sinB + x1 * cosB;
                const float y2 = circley * cosB - x1 * sinB;

                const float ooz = 1.0f / (z1 + 5.0f);   // 1/z 投影
                const int xp = static_cast<int>(W / 2 + 55 * ooz * x2);
                const int yp = static_cast<int>(H / 2 - 27 * ooz * y2);
                if (xp < 0 || xp >= W || yp < 0 || yp >= H) continue;

                const int idx = yp * W + xp;
                if (ooz > zbuf[idx]) {
                    zbuf[idx] = ooz;
                    // 简单方向光照明
                    const float L = cosp * cost * sinB - cosA * cost * sinp
                                  - sinA * sint + cosB * (cosA * sint - cost * sinA * sinp);
                    int lum = static_cast<int>(8 * L);
                    if (lum < 0) lum = 0;
                    if (lum > 11) lum = 11;
                    out[idx] = shades[lum];
                }
            }
        }

        COORD pos{ 0, 0 };
        SetConsoleCursorPosition(hOut, pos);
        for (int y = 0; y < H; ++y) {
            std::fwrite(out + y * W, 1, W, stdout);
            std::fputc('\n', stdout);
        }
        std::fflush(stdout);
        A += 0.04f;
        B += 0.02f;
        Sleep(25);
    }
}
