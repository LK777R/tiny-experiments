// fractal.cpp - 无第三方依赖的多线程 Mandelbrot 渲染器（输出 24-bit BMP）
// 用途：用本机 CPU 全核跑一次真实计算负载，并生成一张可看的图。
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

constexpr int kWidth = 1920;
constexpr int kHeight = 1080;
constexpr int kMaxIter = 800;

struct RGB { uint8_t b, g, r; };

// 平滑着色 + 余弦调色板
RGB palette(double nu) {
    const double t = nu / 60.0;
    const double a = 2.0 * 3.141592653589793;
    auto wave = [&](double phase, double center, double amp) {
        return static_cast<uint8_t>(std::clamp(center + amp * std::cos(a * (t + phase)), 0.0, 255.0));
    };
    return RGB{ wave(0.00, 128, 127), wave(0.15, 128, 127), wave(0.32, 128, 127) };
}

RGB mandelbrot(double cx, double cy) {
    double zx = 0.0, zy = 0.0;
    double zx2 = 0.0, zy2 = 0.0;
    int iter = 0;
    while (zx2 + zy2 <= 256.0 && iter < kMaxIter) {
        zy = 2.0 * zx * zy + cy;
        zx = zx2 - zy2 + cx;
        zx2 = zx * zx;
        zy2 = zy * zy;
        ++iter;
    }
    if (iter >= kMaxIter) return RGB{ 8, 8, 12 };  // 集合内部：近黑
    const double logZn = std::log(zx2 + zy2) * 0.5;
    const double nu = static_cast<double>(iter) + 1.0 - std::log(logZn / std::log(2.0)) / std::log(2.0);
    return palette(std::max(0.0, nu));
}

void writeBMP(const char* path, const std::vector<RGB>& px) {
    FILE* f = nullptr;
    fopen_s(&f, path, "wb");
    if (!f) { std::fprintf(stderr, "cannot open %s\n", path); return; }

    const uint32_t rowBytes = ((kWidth * 3 + 3) / 4) * 4;
    const uint32_t imageSize = rowBytes * kHeight;
    const uint8_t fileHeader[14] = {
        'B', 'M',
        static_cast<uint8_t>((54 + imageSize) >> 0), static_cast<uint8_t>((54 + imageSize) >> 8),
        static_cast<uint8_t>((54 + imageSize) >> 16), static_cast<uint8_t>((54 + imageSize) >> 24),
        0, 0, 0, 0, 54, 0, 0, 0
    };
    const uint8_t dibHeader[40] = {
        40, 0, 0, 0,
        static_cast<uint8_t>(kWidth >> 0), static_cast<uint8_t>(kWidth >> 8),
        static_cast<uint8_t>(kWidth >> 16), static_cast<uint8_t>(kWidth >> 24),
        static_cast<uint8_t>(kHeight >> 0), static_cast<uint8_t>(kHeight >> 8),
        static_cast<uint8_t>(kHeight >> 16), static_cast<uint8_t>(kHeight >> 24),
        1, 0, 24, 0,
        0, 0, 0, 0,
        static_cast<uint8_t>(imageSize >> 0), static_cast<uint8_t>(imageSize >> 8),
        static_cast<uint8_t>(imageSize >> 16), static_cast<uint8_t>(imageSize >> 24),
        0, 0, 0, 0, 0, 0, 0, 0
    };
    std::fwrite(fileHeader, 1, 14, f);
    std::fwrite(dibHeader, 1, 40, f);

    std::vector<uint8_t> row(rowBytes, 0);
    // BMP 自底向上
    for (int y = kHeight - 1; y >= 0; --y) {
        for (int x = 0; x < kWidth; ++x) {
            const RGB c = px[static_cast<size_t>(y) * kWidth + x];
            row[x * 3 + 0] = c.b;
            row[x * 3 + 1] = c.g;
            row[x * 3 + 2] = c.r;
        }
        std::fwrite(row.data(), 1, rowBytes, f);
    }
    std::fclose(f);
}

} // namespace

int main() {
    std::vector<RGB> pixels(static_cast<size_t>(kWidth) * kHeight);

    // 取景：Mandelbrot 经典"海马谷"区域
    const double xMin = -0.743643887037151;
    const double yMin =  0.131825904205330;
    const double span =  0.00080 * (static_cast<double>(kWidth) / kHeight) * (16.0 / 9.0) * 2.2;
    const double xSpan = span;
    const double ySpan = span * kHeight / kWidth;

    const auto t0 = std::chrono::steady_clock::now();
    #pragma omp parallel for schedule(dynamic, 8)
    for (int y = 0; y < kHeight; ++y) {
        const double cy = yMin + (1.0 - static_cast<double>(y) / kHeight) * ySpan;
        for (int x = 0; x < kWidth; ++x) {
            const double cx = xMin + static_cast<double>(x) / kWidth * xSpan;
            pixels[static_cast<size_t>(y) * kWidth + x] = mandelbrot(cx, cy);
        }
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    writeBMP("fractal_1080p.bmp", pixels);
    std::printf("Resolution : %dx%d\n", kWidth, kHeight);
    std::printf("Max iter   : %d\n", kMaxIter);
#ifdef _OPENMP
    std::printf("OpenMP     : ON, max threads = %d\n", omp_get_max_threads());
#else
    std::printf("OpenMP     : OFF\n");
#endif
    std::printf("Render time: %.1f ms\n", ms);
    std::printf("Output     : fractal_1080p.bmp\n");
    return 0;
}
