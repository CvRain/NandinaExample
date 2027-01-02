![nandina_cover](docs/images/nandina_cover_2.jpg)

<div align="center">

# NandinaExample · 南天竹示例仓库

**面向 [NandinaUI](https://github.com/CvRain/NandinaUI) 的官方示例代码与入门演示仓库，帮助你通过可直接运行的 C++26 桌面程序快速上手。**

[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
![C++](https://img.shields.io/badge/C%2B%2B-26-00599C.svg)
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
│   ├── 03_button_interaction/   # 第 3 章：按钮外观配置与交互回调
│   ├── 04_more_complete_window/ # 第 4 章：自定义窗口、on_setup 与首个路由页
│   ├── 05_layout_system/        # 第 5 章：布局系统与计数器界面骨架
│   ├── 06_signal_system/        # 第 6 章：响应式信号、派生值与属性绑定
│   ├── 07_page_and_navigation/  # 第 7 章：多文件工程、路由守卫重定向、常驻壳层与 NanStore
│   └── 08_theme_and_resources/  # 第 8 章：内置主题族与亮暗外观、本地目录头像图片与自定义字体
├── guides/                      # 与 NandinaUI《主题指南》与综合实战案例配套的可运行工程
│   ├── 01_forms_and_validation/ # 01：响应式表单、实时校验与错误聚焦
│   ├── 02_desktop_layouts/      # 02：三栏工作台、限宽阅读列、媒体网格与 AnchorCanvas
│   ├── 03_overlays_and_menus/   # 03：全部 9 种浮层、弹窗与菜单组合演示
│   ├── 04_data_views/           # 04：1000 行 DataTable / ListView / TreeView 虚拟化视图
│   ├── 05_app_architecture/     # 05：模块化路由、分组侧栏、NanStore 与 defer_section
│   ├── 06_async_and_loading_states/ # 06：AsyncScope 后台任务、进度条与四态加载反馈
│   ├── 07_motion_and_reduced_motion/ # 07：.behavior / .spring / 动画组与减弱动效
│   ├── 08_theming_and_branding/ # 08：自定义亮暗品牌主题族、实例覆写与对比度门禁
│   ├── 10_custom_widgets/       # 10：自定义 NanControl（StepGauge）、ComponentTraits 与无障碍
│   ├── case_auth_flow/          # 案例 1：用户登录与注册页
│   ├── case_link_game/          # 案例 2：连连看小游戏
│   ├── case_settings_center/    # 案例 3：桌面应用设置中心
│   └── case_task_workbench/     # 案例 4：任务管理工作台
├── examples/                    # 独立专题示例与演示程序
│   ├── 01_hello_nandina/        # 最小声明式 DSL 页面示例
│   └── 02_hello_window/         # 命令式 vs 声明式写法与自定义 NanWindow / 路由
├── tests/                       # 不需要桌面会话的示例回归测试
├── subprojects/
│   └── nandina/                 # NandinaUI 框架本体（Git Submodule）
└── docs/images/                 # 封面与展示素材
```

### 入门指南配套代码（`getting_started/`）

与主仓库 [NandinaUI 入门指南](https://github.com/CvRain/NandinaUI/blob/main/docs/getting_started/README.md) 对应，循序渐进演示核心概念：

| 目标名 | 源码路径 | 核心内容 |
| --- | --- | --- |
| `03_button_interaction` | [getting_started/03_button_interaction/main.cpp](getting_started/03_button_interaction/main.cpp) | 使用 `app::run` 启动应用，配置 `Button` 的 `tone` / `treatment` / `size` 与完整交互事件回调（点击、按压、释放、取消、悬停、焦点） |
| `04_more_complete_window` | [getting_started/04_more_complete_window/main.cpp](getting_started/04_more_complete_window/main.cpp) | 对应第 4 章「更完整的窗口」。继承 `NanWindow`，在 `on_setup()` 中注册路由表并启动首个 `Page` |
| `05_layout_system` | [getting_started/05_layout_system/main.cpp](getting_started/05_layout_system/main.cpp) | 对应第 5 章「使用布局系统组织界面」。用 `Padding`、`Column`、`Row`、`Grid`、`Expanded` 搭出自适应计数器骨架 |
| `06_signal_system` | [getting_started/06_signal_system/main.cpp](getting_started/06_signal_system/main.cpp) | 对应第 6 章「用信号驱动界面更新」。用 `Signal`、`Computed`、`Effect`、`batch` 与统一 DSL 属性绑定驱动计数器 |
| `07_page_and_navigation` | [getting_started/07_page_and_navigation/](getting_started/07_page_and_navigation/) | 对应第 7 章「页面、路由与常驻框架」。多文件账号中心演示模块化路由、受保护页重定向、强类型参数页、`set_shell` 分组侧边栏、`NanStore` 与 `defer_section` 渐进加载 |
| `08_theme_and_resources` | [getting_started/08_theme_and_resources/](getting_started/08_theme_and_resources/) | 对应第 8 章「主题、字体与资源入门」。在账号中心上增加 4 套内置主题族与亮暗外观实时切换、`mount_directory` 本地目录头像（`alice` / `bob` 不同图片）与自定义等宽字体族 |

### 主题指南与综合案例配套工程（`guides/`）

与主仓库 [NandinaUI 主题指南](https://github.com/CvRain/NandinaUI/blob/main/docs/guide/README.md) 对应，覆盖高频桌面开发场景与 4 个综合作品：

| 目标名 | 源码路径 | 核心内容 |
| --- | --- | --- |
| `guide_01_forms_and_validation` | [guides/01_forms_and_validation/main.cpp](guides/01_forms_and_validation/main.cpp) | `TextField` / `TextArea` / `Select` / `Combobox` / `RadioGroup` / `Switch` / `Checkbox` 实时校验与首个非法字段聚焦 |
| `guide_02_desktop_layouts` | [guides/02_desktop_layouts/main.cpp](guides/02_desktop_layouts/main.cpp) | 固定侧栏 + `Resizable` 三栏工作台、`.max_width(...)` 居中阅读列、`Grid` + `AspectRatio` 媒体卡与 `AnchorCanvas` 角标 |
| `guide_03_overlays_and_menus` | [guides/03_overlays_and_menus/main.cpp](guides/03_overlays_and_menus/main.cpp) | `Dialog`（含内嵌 `Select`）、`AlertDialog`、`Sheet`、`CommandPalette`、`Popover`、`DropdownMenu`、`ContextMenu`、`HoverCard`、`Tooltip` |
| `guide_04_data_views` | [guides/04_data_views/main.cpp](guides/04_data_views/main.cpp) | 1000 行可排序 `DataTable`（自定义徽章委托）、复用同模型的 `ListView` 与 `TreeView` 目录树 |
| `guide_05_app_architecture` | [guides/05_app_architecture/main.cpp](guides/05_app_architecture/main.cpp) | 模块化 `Routes::add`、自动分组侧栏、`WorkspaceStore`、强类型参数页、`defer_section` 与耗时观测 |
| `guide_06_async_and_loading_states` | [guides/06_async_and_loading_states/main.cpp](guides/06_async_and_loading_states/main.cpp) | `AsyncScope::run` + `CancellationToken` + `UiDispatcher` 节流进度与 `Skeleton` / `Spinner` / `ProgressBar` / `EmptyState` / `Alert` |
| `guide_07_motion_and_reduced_motion` | [guides/07_motion_and_reduced_motion/main.cpp](guides/07_motion_and_reduced_motion/main.cpp) | `.behavior` / `.spring` / `parallel` 入场动画组与 `MotionPreference::reduced` 实时切换 |
| `guide_08_theming_and_branding` | [guides/08_theming_and_branding/main.cpp](guides/08_theming_and_branding/main.cpp) | `register_family_pair` 自定义亮暗品牌族、实例 `set_override` 与 `ThemeContrastMode::enforce` 对比度拦截 |
| `guide_10_custom_widgets` | [guides/10_custom_widgets/main.cpp](guides/10_custom_widgets/main.cpp) | 主题感知 `StepGauge` 自定义 `NanControl`、`ComponentTraits` 双向信号绑定与完整无障碍语义动作 |
| `case_auth_flow` | [guides/case_auth_flow/main.cpp](guides/case_auth_flow/main.cpp) | 案例 1：登录/注册卡片页、`AuthStore`、`AsyncScope` 模拟鉴权与工作区首页跳转 |
| `case_link_game` | [guides/case_link_game/main.cpp](guides/case_link_game/main.cpp) | 案例 2：6×8 连连看小游戏、两拐点 BFS 寻路、透明穿透自绘折线层、消除动效与结算弹窗 |
| `case_settings_center` | [guides/case_settings_center/main.cpp](guides/case_settings_center/main.cpp) | 案例 3：双栏设置中心、实时预览主题/缩放/动效、`is_dirty` 脏检测与 `AlertDialog` 回滚拦截 |
| `case_task_workbench` | [guides/case_task_workbench/main.cpp](guides/case_task_workbench/main.cpp) | 案例 4：任务管理工作台、搜索与可移除 `Chip` 筛选、`DataTable`、右侧 `Sheet` 详情抽屉与 `CommandPalette` |

### 独立示例（`examples/`）

| 目标名 | 源码路径 | 核心内容 |
| --- | --- | --- |
| `01_hello_nandina` | [examples/01_hello_nandina/main.cpp](examples/01_hello_nandina/main.cpp) | 使用 `NanApplication::run_page` 与声明式 DSL 创建居中 `Label` 的最小窗口程序 |
| `02_hello_window` | [入口](examples/02_hello_window/main.cpp) · [页面与路由](examples/02_hello_window/main_window.hpp) | 用按钮在命令式页面与声明式 DSL 页面之间往返，比较同一控件树的两种写法 |

## 快速开始

### 环境要求

- **Linux 桌面**（Wayland / X11）使用支持 C++26 的 GCC ≥ 16 或 Clang ≥ 21，需要 `pkg-config`、OpenSSL ≥ 3.0 与 X11 / Wayland 图形开发库。
- **Windows** 仍为实验性支持。按锁定框架的版本要求，使用 Visual Studio 2026（MSVC ≥ 19.50）或 MSYS2 UCRT64（GCC ≥ 16）。
- **通用工具** 包括 Git、Meson（建议 ≥ 1.7，CI 使用 1.7.2）、Ninja、CMake 和 Python 3。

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

### 2. 准备构建环境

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

<details>
<summary><strong>Windows（MSVC）</strong></summary>

安装 Visual Studio 的「使用 C++ 的桌面开发」工作负载、Windows SDK 和 Python 3。在 **x64 Native Tools Command Prompt for VS** 中进入仓库根目录，确认 `cl`、`meson`、`ninja` 和 `cmake` 都能找到。缺少构建工具时，可在 Python 虚拟环境内执行 `python -m pip install meson ninja cmake`。

根工程与框架都优先请求 `c++26`。如果 Meson 的 MSVC 选项只提供 `c++latest`，构建会自动选择 `/std:c++latest`。这仍需要支持相应 C++ 特性的编译器。若在 `typography_scale.hpp` 遇到 `C3615`，请先用 `cl` 检查工具集版本。

</details>

<details>
<summary><strong>Windows（MSYS2 UCRT64）</strong></summary>

在 [MSYS2 UCRT64 终端](https://www.msys2.org/docs/environments/)中安装工具和依赖，包括 UCRT64 版 [Meson](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-meson)。

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,meson,ninja,cmake,pkgconf,python,openssl,zlib}
g++ --version
```

在同一个终端中完成配置、编译和运行，确保能找到 UCRT64 的运行时 DLL。切换 MSVC 与 GCC 时，请分别使用不同的构建目录。

</details>

### 3. 配置与编译

在仓库根目录配置构建目录，然后编译全部示例。

```bash
meson setup buildDir
meson compile -C buildDir
```

如果 Linux 上安装了多个编译器，可以在第一次配置时用 `CC=clang-21 CXX=clang++-21 meson setup buildDir` 指定版本。只要构建目录已经配置好，就可以单独编译一个示例。

```bash
meson compile -C buildDir 01_hello_nandina
```

### 4. 运行示例

```bash
./buildDir/examples/01_hello_nandina/01_hello_nandina
./buildDir/examples/02_hello_window/02_hello_window
./buildDir/getting_started/03_button_interaction/03_button_interaction
./buildDir/getting_started/04_more_complete_window/04_more_complete_window
./buildDir/getting_started/05_layout_system/05_layout_system
./buildDir/getting_started/06_signal_system/06_signal_system
./buildDir/getting_started/07_page_and_navigation/07_page_and_navigation
./buildDir/getting_started/08_theme_and_resources/08_theme_and_resources
```

以上命令适用于 Linux。Windows 可运行对应目录中的 `.exe`，例如 `.\buildDir\examples\02_hello_window\02_hello_window.exe`。每条命令都会打开一个窗口，关闭后再运行下一条。首次运行可以按下面的方法检查交互。

| 示例 | 操作与预期结果 |
| --- | --- |
| `01_hello_nandina` | 窗口中央显示 `Hello nandina`，调整窗口大小时文字保持居中。 |
| `02_hello_window` | 点击 **Show declarative UI** 进入声明式页面，再点击 **Show imperative UI** 返回。也可以在按钮获得焦点后用 Enter 或空格激活。 |
| `03_button_interaction` | 从终端启动。按下按钮后把指针移到按钮外，观察取消日志。再次在按钮内按下并释放，观察点击日志。 |
| `04_more_complete_window` | 启动后显示首个路由页，点击中央按钮跳转到第二个页面。 |
| `05_layout_system` | 展示 114 计数器布局骨架，拖动缩放窗口观察卡片、`Grid` 与底栏的自适应表现。 |
| `06_signal_system` | 点击 `-1` / `+1` / `-5` / `+5` 更新数值并观察终端日志；点击 `OK` 锁定全部增减按钮并切换为 `ghost` 样式；点击 `Reset` 在单次 `batch` 中解锁并复位回 `114`。 |
| `07_page_and_navigation` | 启动后位于概览首页；未登录点击左侧「个人信息」会重定向至登录页，用演示账号（`alice` / `123456`）登录后自动回跳个人信息页并渐进加载最近活动，可继续进入带参详情页或点击「退出登录」。 |
| `08_theme_and_resources` | 侧边栏底部可实时切换 4 套内置主题族与暗色模式；分别用 `alice` 与 `bob`（密码 `123456`）登录，可在侧边栏缩略图与个人信息页查看不同本地头像，并在账号标识与权限清单中观察自定义等宽字体与中文自动回退效果。 |

#### 对照源码看页面切换与响应式绑定

在 [main_window.hpp](examples/02_hello_window/main_window.hpp) 中，先看 `MainWindow::on_setup()` 如何注册两个页面，再比较两个 `build()`。路由按页面类型查找，`RouteOptions::address` 用于显示。按钮回调在页面构建完成后才执行，因此按值捕获 `context.navigation()`，避免保留对临时 `PageContext` 的引用。

在 [06_signal_system/main.cpp](getting_started/06_signal_system/main.cpp) 中，所有状态都托管在页面作用域的 `ui.signal(...)` / `ui.computed(...)` 中，直接通过 `.text(text_value)`、`.disabled(locked)`、`.treatment(button_treatment)` 绑定到控件 DSL，按钮回调只修改状态本身，不再手动持有或修改其他控件指针。

### 5. 运行回归测试

在仓库根目录执行下列命令。Meson 会按需编译测试程序，平时只编译示例时会跳过它。

```bash
meson test -C buildDir --print-errorlogs
```

回归测试无需打开原生窗口：

- [`hello_window_navigation`](tests/hello_window_navigation.cpp) 使用内置字体，向示例的控件树派发 Enter 和空格键，检查起始页、进入声明式页面和返回起始页三个状态。
- [`signal_counter`](tests/signal_counter.cpp) 校验第 6 章计数器对应的 `set()` / `update()`、`OK` 锁定与 `ghost` 样式切换、`peek()` 非追踪语义，以及 `reactive::batch()` 批量复位与同值去重。
- [`page_and_navigation`](tests/page_and_navigation.cpp) 无头校验第 7 章账号中心工程：分组路由元数据、带参页无参拦截（`requires_params`）、未登录重定向、登录后自动挂载 `defer_section`、强类型传参跳转与退出登录守卫。
- [`theme_and_resources`](tests/theme_and_resources.cpp) 无头校验第 8 章主题与资源工程：`mount_directory` 挂载本地图片与字体资源、双头像解码、`register_font_family` 注册、内置主题族与亮暗偏好切换，以及 `alice` / `bob` 头像 URI 响应式更新。

## 构建说明与常用选项

根 [meson.build](meson.build) 已针对示例使用场景预设了消费者选项：

- 默认使用静态链接（`default_library=static`），减少运行时的 `.so` 依赖；
- 默认关闭 `NandinaUI` 内部维护开关（`build_tests=false`、`showcase=false`、`playground=false`、`sdl_page_probe=false`、`physics2d=disabled`、`window_tests=disabled`），让构建过程和 IDE 目标列表更聚焦于示例本身；
- 默认使用 `sdl3_source=auto`，系统存在 SDL3 ≥ 3.4.0 时直接复用，否则自动构建内置版本。

如需覆盖任意子项目选项，可通过 `-Dnandina:<option>=<value>` 传入，例如：

```bash
# 在已有构建目录改用内置 SDL3 并仅启用 X11 后端
meson configure buildDir -Dnandina:sdl3_source=vendored -Dnandina:linux_window_system=x11

# 为需要使用 2D 物理桥接的示例开启 Box2D
meson configure buildDir -Dnandina:physics2d=enabled
```

切换分支或拉取示例更新后，使用仓库记录的框架版本重新构建。

```bash
git submodule update --init --recursive
meson compile -C buildDir
```

如果 Meson 找不到 `nandina`，请先确认 `subprojects/nandina/meson.build` 存在。`git submodule update --remote` 会切换到上游分支的新提交，只在主动升级框架并准备重新验证示例时使用。

## 如何新增一个示例

1. 在 `examples/` 或 `getting_started/` 下创建新目录，例如 `examples/03_my_example/`。可以复制 [最小窗口的 main.cpp](examples/01_hello_nandina/main.cpp) 作为起点，修改窗口标题，并在新目录中创建以下 `meson.build`。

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

3. 如果已有 `buildDir`，先让 Meson 重新读取目标列表，再按名称编译和运行。跳过这一步可能会看到 `target not found`。首次配置请用 `meson setup buildDir`。

```bash
meson setup --reconfigure buildDir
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
