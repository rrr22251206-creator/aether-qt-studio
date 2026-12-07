# AetherQt Studio — Windows Native C++/Qt Hardware Telemetry & Particle Physics Workbench

<p align="center">
  <strong>基于 C++14 + Qt Widgets (Qt 5 / Qt 6) + Win32 原生系统 API 的高性能桌面工作台</strong>
</p>

<p align="center">
  <a href="https://github.com/rrr22251206-creator/aether-qt-studio/releases"><strong>📦 下载免安装便携版 Windows .exe (Releases)</strong></a>
  &nbsp;·&nbsp;
  Zero Third-Party Dependencies beyond Qt Widgets &amp; Win32 SDK
</p>

---

## ✨ 功能亮点 Features

1. **Windows 原生硬件实时监控仪（Win32 System API + `QPainter` 示波器）**
   - 直接调用底层 Win32 API（`GetSystemTimes`、`GlobalMemoryStatusEx`、`GetDiskFreeSpaceExW`、`GetSystemInfo`、`GetTickCount64`）零开销采集系统指标。
   - 自绘抗锯齿双通道实时波形图（**CPU 总体负载 %**、**物理内存占用 GB / %**）与本地磁盘渐变容量进度条。
2. **原生 C++ 高性能粒子物理引擎（微秒级 `μs` 实时耗时遥测）**
   - 直接操作 `QImage::scanLine` 连续内存指针实现高速轨迹衰减与发光叠加渲染，支持 **5,500+ 发光粒子 60 FPS** 丝滑交互。
   - 左上角 HUD 实时显示 `QElapsedTimer` 纳秒计时器测得的 **微秒级（`μs`）C++ 物理步长耗时**。
   - 内置 3 种物理场模式（**星系引力旋涡**、**双核轨道共振**、**重力粒子喷泉**）与 3 套高对比霓虹主题色。
3. **跨构建系统与跨版本兼容**
   - 同时提供 **`CMakeLists.txt`（兼容 Qt 5 / Qt 6 + MSVC / MinGW）** 与 **`AetherQtStudio.pro`（qmake）**。
   - 内置 `--smoke-test` 自动化冒烟测试模式，配合 GitHub Actions 在 `windows-latest` 自动编译、通过 `windeployqt` 打包并执行无头启动测试。

---

## 🖱️ 画布交互操作 Controls

| 操作 | 效果 |
| :--- | :--- |
| **鼠标左键拖拽** | 在光标处生成旋转引力漩涡吸引周围粒子 |
| **鼠标右键点击** | 在点击处释放超新星径向冲击波 |
| **鼠标滚轮上下** | 动态缩放光标引力场作用半径 |
| **右侧控制面板** | 实时调节粒子数量（400–5500）、引力强度、阻尼系数、物理场预设与色彩主题 |

---

## 🏗️ 项目结构 Architecture

```text
aether-qt-studio/
├── src/
│   ├── SystemMonitor.h/.cpp        # Win32 API CPU/内存/磁盘/运行时间采样器
│   ├── TelemetryChartWidget.h/.cpp # QPainter 自定义抗锯齿硬件示波器面板
│   ├── ParticleCanvasWidget.h/.cpp # QImage 扫描线直写 C++ 粒子物理沙盒画布
│   ├── MainWindow.h/.cpp           # 三栏式深色工作室布局与交互逻辑
│   └── main.cpp                    # 高分屏适配、深色 QSS 样式表与 --smoke-test 入口
├── CMakeLists.txt                  # CMake 构建配置（支持 Qt 5 & Qt 6）
├── AetherQtStudio.pro              # qmake 构建配置（支持 Qt Creator 一键打开）
├── build_and_run.bat               # 本地 MinGW + windeployqt 一键编译打包并运行脚本
└── .github/workflows/
    └── build-windows.yml           # GitHub Actions Windows 自动编译、打包与冒烟测试
```

---

## 🚀 本地编译指南 Build from Source

### 方式 A：使用 CMake（推荐，支持 Qt 5 / Qt 6）

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/5.9.9/mingw53_32"
cmake --build build --config Release --parallel
```

### 方式 B：使用 qmake + MinGW（或直接双击 `build_and_run.bat`）

```powershell
mkdir build; cd build
qmake ../AetherQtStudio.pro "CONFIG+=release"
mingw32-make -j8 -f Makefile.Release
windeployqt release/AetherQtStudio.exe
```

---

## 📄 License

[MIT](./LICENSE) © 2026 [rrr22251206-creator](https://github.com/rrr22251206-creator)
