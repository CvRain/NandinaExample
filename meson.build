# ─────────────────────────────────────────────────────────────────────────
# NandinaUI 示例仓库 · 根构建文件
#
# 本仓库只负责“示例程序”本身。NandinaUI 以源码子项目的形式引入，因此它的
# 构建图会并入本工程；下面显式关闭所有仅供框架维护者使用的开关，让 IDE 的
# 构建目标列表里不再出现测试、showcase、notebook、probe、playground。
# 第三方依赖（FreeType/HarfBuzz/FriBiDi/SDL3…）仍由 NandinaUI 的构建图提供，
# 这是源码集成的固有行为，说明见 README.md 的构建选项部分。
# ─────────────────────────────────────────────────────────────────────────

project(
    'nandina-examples',
    'cpp',
    version: '0.1.0',
    default_options: [
        # 与框架一致，优先使用 C++26。Meson 1.7 在 MSVC 下用 c++latest。
        'cpp_std=c++26,c++latest',
        # 子项目会继承主项目的 default_library。缺省时 FreeType / HarfBuzz 会被
        # 构建成共享库，示例可执行文件会额外依赖 .so；这里固定为静态链接。
        'default_library=static',
    ],
)

# NandinaUI 消费者配置：关闭框架开发期开关。
# 这些值只是默认值，仍可用 -Dnandina:<option>=<value> 单独覆盖。
nandina_consumer_options = [
    'build_tests=false',      # Catch2 与 tests/，仅框架维护者需要
    'showcase=false',         # 组件 showcase 应用
    'playground=false',       # 未跟踪的本地 playground
    'sdl_page_probe=false',   # 跨平台页面探测程序
    'physics2d=disabled',     # 示例不需要 Box2D
    'window_tests=disabled',  # 需要真实窗口的测试
    # 系统 SDL3 优先：vendored SDL3 走 CMake 构建，会额外产生约 50 个 target。
    # 系统没有 SDL3 >= 3.4.0 时自动回退到 vendored。
    'sdl3_source=auto',
]

nandina_subproject = subproject(
    'nandina',
    default_options: nandina_consumer_options,
)
nandina_dep = nandina_subproject.get_variable('nandina_dep')

# Meson 1.7 从 CMake 导入 SDL3 静态库时，会遗漏部分 Windows 链接依赖。
# 系统 SDL3 和共享库使用各自提供的链接选项。
if (host_machine.system() == 'windows'
    and nandina_subproject.get_variable('sdl3_origin') == 'vendored'
    and nandina_subproject.get_variable('sdl3_linkage') == 'static')
    cpp = meson.get_compiler('cpp')
    sdl_windows_libs = []
    foreach lib : ['winmm', 'imm32', 'version', 'setupapi', 'dinput8']
        sdl_windows_libs += cpp.find_library(lib)
    endforeach
    nandina_dep = declare_dependency(dependencies: [nandina_dep] + sdl_windows_libs)
endif

subdir('examples')
subdir('getting_started')
subdir('guides')
subdir('tests')
