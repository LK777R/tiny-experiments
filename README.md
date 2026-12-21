# tiny-experiments

零依赖的 C++ 小实验。这里不放猫。

- `fractal/` — OpenMP 多线程 Mandelbrot 渲染器，1080p / 800 次迭代 / 32 线程约 128ms。
- `spin_donut/` — Win32 控制台 ASCII 3D 甜甜圈，软件光栅化 + z-buffer。

本机编译示例（MSVC）：
```
cl /nologo /O2 /openmp /utf-8 /std:c++17 /EHsc fractal.cpp
cl /nologo /O2 /utf-8 /std:c++17 /EHsc spin_donut.cpp
```
