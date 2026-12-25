![nandina_cover](docs/images/nandina_cover_2.jpg)

<div align="center">

# NandinaExample · 南天竹示例仓库

**面向 [NandinaUI](https://github.com/CvRain/NandinaUI) 的官方示例代码与入门演示仓库，帮助你通过可直接运行的 C++26 桌面程序快速上手。**

[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-26-00599C.svg)]()
[![NandinaUI](https://img.shields.io/badge/Framework-NandinaUI-2F855A.svg)](https://github.com/CvRain/NandinaUI)
[![Examples CI](https://github.com/CvRain/NandinaExample/actions/workflows/ci.yml/badge.svg)](https://github.com/CvRain/NandinaExample/actions/workflows/ci.yml)

</div>

## 简介

本仓库是 **NandinaUI（南天竹）** 的独立示例与教学代码仓库，通过 Git Submodule（`subprojects/nandina`）以源码子项目的方式集成框架本体，提供从「最小窗口」「按钮交互」「布局系统」到后续完整桌面应用的渐进式 C++26 示例。

### NandinaUI 生态仓库划分

| 仓库 | 定位 |
| --- | --- |
| **[NandinaUI](https://github.com/CvRain/NandinaUI)** | 核心 C++26 原生桌面 GUI 框架、官方 `showcase` 组件实验室、自动化测试与主文档 |
| **NandinaExample（本仓库）** | 独立可运行的示例程序、入门指南配套代码与典型场景演示 |
| **[NandinaExtension](https://github.com/CvRain/NandinaExtension)** | 可选扩展库，承载系统信息、硬件查询、桌面环境便捷接口等附加能力 |

## 目录结构与示例一览

```text
NandinaExample/
├── meson.build                  # 根构建配置（引入 subprojects/nandina 并关闭框架开发期开关）
├── getting_started/             # 与 NandinaUI《入门指南》章节配套的参考代码
│   ├── 03_button_interaction/   # 按钮外观配置与交互回调
│   └── 04_layout_system/        # 页面路由与布局系统起步骨架
├── examples/                    # 独立专题示例与演示程序
│   ├── 01_hello_nandina/        # 最小声明式 DSL 页面示例
│   └── 02_hello_window/         # 命令式 vs 声明式写法与自定义 NanWindow / 路由
├── subprojects/
│   └── nandina/                 # NandinaUI 框架本体（Git Submodule）
└── docs/images/                 # 封面与展示素材
```

### 入门指南配套代码（`getting_started/`）

与主仓库 [NandinaUI 入门指南](https://github.com/CvRain/NandinaUI/blob/main/docs/getting_started/README.md) 对应，循序渐进演示核心概念：

| 目标名 | 源码路径 | 核心内容 |
| --- | --- | --- |
| `03_button_interaction` | [getting_started/03_button_interaction/main.cpp](getting_started/03_button_interaction/main.cpp) | 使用 `app::run` 启动应用，配置 `Button` 的 `tone` / `treatment` / `size` 与完整交互事件回调（点击、按压、释放、取消、悬停、焦点） |
| `04_layout_system` | [getting_started/04_layout_system/main.cpp](getting_started/04_layout_system/main.cpp) | 使用 `NanWindow`、`Page` 与 `Routes` 搭建页面骨架，作为布局系统章节的起点工程 |

### 独立示例（`examples/`）

| 目标名 | 源码路径 | 核心内容 |
| --- | --- | --- |
| `01_hello_nandina` | [examples/01_hello_nandina/main.cpp](examples/01_hello_nandina/main.cpp) | 使用 `NanApplication::run_page` 与声明式 DSL 创建居中 `Label` 的最小窗口程序 |
| `02_hello_window` | [examples/02_hello_window/main.cpp](examples/02_hello_window/main.cpp) | 对比命令式与声明式 DSL 两种界面写法，演示自定义 `NanWindow`、`RouteOptions` 与页面路由 |

> 示例库正在随 NandinaUI 1.0 文档持续扩充，后续将陆续补齐布局演练、响应式信号、多页面导航与综合桌面应用示例。

## 快速开始

### 环境要求

- **操作系统**：Linux 桌面（Wayland / X11，正式支持）；Windows（实验性支持，配置方式参见 [NandinaUI 主仓库说明](https://github.com/CvRain/NandinaUI#快速开始)）
- **编译器**：支持 C++26 的 **GCC ≥ 16** 或 **Clang ≥ 21**
- **构建工具**：Meson（建议 ≥ 1.7）、Ninja、CMake、Python 3、`pkg-config`
- **系统依赖（Linux）**：OpenSSL ≥ 3.0 与 X11 / Wayland 图形开发库

> SDL3、FreeType、HarfBuzz、FriBidi、utf8proc、spdlog、toml++、nlohmann/json 等第三方库由 NandinaUI 的 Meson wrap 自动拉取并默认静态编译；当系统已安装 SDL3 ≥ 3.4.0 时，本仓库默认优先复用系统 SDL3（`sdl3_source=auto`），否则自动回退到内置源码构建。

### 1. 克隆仓库（包含子模块）

```bash
git clone --recursive https://github.com/CvRain/NandinaExample.git
cd NandinaExample
```

如果此前已直接克隆但未拉取子模块，请补执行：

```bash
git submodule update --init --recursive
```

### 2. 安装系统依赖（Linux）

<details>
<summary><strong>Debian / Ubuntu</strong></summary>

1. 安装构建工具与图形开发库：

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  git ca-certificates curl python3 python3-pip ninja-build pkg-config cmake \
  zlib1g-dev libssl-dev \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libxss-dev libxtst-dev libgl1-mesa-dev libglu1-mesa-dev
```

如需 Wayland 支持，额外安装：

```bash
sudo apt-get install -y --no-install-recommends \
  libwayland-dev libxkbcommon-dev wayland-protocols libdecor-0-dev
```

2. 安装支持 C++26 的编译器（GCC ≥ 16 或 Clang ≥ 21）及新版 Meson（如 `pipx install meson` 或 `python3 -m pip install meson`）。

</details>

<details>
<summary><strong>Fedora</strong></summary>

```bash
sudo dnf install -y \
  git python3 ninja-build cmake pkgconf-pkg-config \
  zlib-ng-compat-devel openssl-devel \
  libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel \
  libXScrnSaver-devel libXtst-devel mesa-libGL-devel mesa-libGLU-devel
```

如需 Wayland 支持，额外安装 `wayland-devel libxkbcommon-devel wayland-protocols-devel libdecor-devel mesa-libEGL-devel`。编译器与 Meson 可通过 `sudo dnf install -y gcc gcc-c++ meson`（Fedora 44+）或 `clang meson`（Fedora 43）安装。

</details>

### 3. 配置与编译

```bash
# 配置构建目录（若需显式指定编译器，可加 CC=clang-21 CXX=clang++-21）
meson setup buildDir

# 编译全部示例
meson compile -C buildDir
```

也可以只编译单个示例目标：

```bash
meson compile -C buildDir 01_hello_nandina
```

### 4. 运行示例

```bash
./buildDir/examples/01_hello_nandina/01_hello_nandina
./buildDir/examples/02_hello_window/02_hello_window
./buildDir/getting_started/03_button_interaction/03_button_interaction
./buildDir/getting_started/04_layout_system/04_layout_system
```

## 构建说明与常用选项

根 [meson.build](meson.build) 已针对示例使用场景预设了消费者选项：

- 默认使用静态链接（`default_library=static`），减少运行时的 `.so` 依赖；
- 默认关闭 `NandinaUI` 内部维护开关（`build_tests=false`、`showcase=false`、`playground=false`、`sdl_page_probe=false`、`physics2d=disabled`、`window_tests=disabled`），让构建过程和 IDE 目标列表更聚焦于示例本身；
- 默认使用 `sdl3_source=auto`，系统存在 SDL3 ≥ 3.4.0 时直接复用，否则自动构建内置版本。

如需覆盖任意子项目选项，可通过 `-Dnandina:<option>=<value>` 传入，例如：

```bash
# 强制使用内置源码构建 SDL3 并仅启用 X11 后端
meson setup buildDir -Dnandina:sdl3_source=vendored -Dnandina:linux_window_system=x11

# 为需要使用 2D 物理桥接的示例开启 Box2D
meson configure buildDir -Dnandina:physics2d=enabled
```

如需将 `subprojects/nandina` 更新至框架最新提交：

```bash
git submodule update --remote subprojects/nandina
```

## 如何新增一个示例

1. 在 `examples/` 或 `getting_started/` 下创建新目录，例如 `examples/03_my_example/`，并放入 `main.cpp` 与 `meson.build`：

```meson
executable(
    '03_my_example',
    'main.cpp',
    dependencies: nandina_dep,
)
```

2. 在对应的 `examples/meson.build`（或 `getting_started/meson.build`）中注册该子目录：

```meson
subdir('03_my_example')
```

3. 重新编译并运行：

```bash
meson compile -C buildDir 03_my_example
./buildDir/examples/03_my_example/03_my_example
```

## 相关资源

- [NandinaUI 主仓库](https://github.com/CvRain/NandinaUI)
- [NandinaUI 入门指南](https://github.com/CvRain/NandinaUI/blob/main/docs/getting_started/README.md)
- [NandinaUI 组件手册](https://github.com/CvRain/NandinaUI/blob/main/docs/components/README.md)
- [NandinaExtension 扩展仓库](https://github.com/CvRain/NandinaExtension)

## 许可证

本项目以 [MIT License](LICENSE) 开源。
