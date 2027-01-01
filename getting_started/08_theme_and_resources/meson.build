theme_and_resources_sources = files(
    'main_window.cpp',
    'routes.cpp',
    'pages/home_page.cpp',
    'pages/login_page.cpp',
    'pages/profile_page.cpp',
    'pages/user_detail_page.cpp',
)

theme_and_resources_assets_dir = (meson.current_source_dir() / 'assets').replace('\\', '/')

theme_and_resources_inc = include_directories('.')

theme_and_resources_lib = static_library(
    '08_theme_and_resources_lib',
    theme_and_resources_sources,
    include_directories: theme_and_resources_inc,
    dependencies: nandina_dep,
)

theme_and_resources_dep = declare_dependency(
    link_with: theme_and_resources_lib,
    include_directories: theme_and_resources_inc,
    dependencies: nandina_dep,
)

executable(
    '08_theme_and_resources',
    'main.cpp',
    cpp_args: [
        '-DNANDINA_EXAMPLE_ASSETS_DIR="' + theme_and_resources_assets_dir + '"',
    ],
    dependencies: theme_and_resources_dep,
)
