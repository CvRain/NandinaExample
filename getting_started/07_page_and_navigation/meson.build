page_and_navigation_sources = files(
    'main_window.cpp',
    'routes.cpp',
    'pages/home_page.cpp',
    'pages/login_page.cpp',
    'pages/profile_page.cpp',
    'pages/user_detail_page.cpp',
)

page_and_navigation_inc = include_directories('.')

page_and_navigation_lib = static_library(
    '07_page_and_navigation_lib',
    page_and_navigation_sources,
    include_directories: page_and_navigation_inc,
    dependencies: nandina_dep,
)

page_and_navigation_dep = declare_dependency(
    link_with: page_and_navigation_lib,
    include_directories: page_and_navigation_inc,
    dependencies: nandina_dep,
)

executable(
    '07_page_and_navigation',
    'main.cpp',
    dependencies: page_and_navigation_dep,
)
