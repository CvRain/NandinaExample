navigation_test = executable(
    'hello_window_navigation_test',
    'hello_window_navigation.cpp',
    dependencies: nandina_dep,
    build_by_default: false,
)
test('hello_window_navigation', navigation_test)

counter_test = executable(
    'signal_counter_test',
    'signal_counter.cpp',
    dependencies: nandina_dep,
    build_by_default: false,
)
test('signal_counter', counter_test)

page_and_navigation_test = executable(
    'page_and_navigation_test',
    'page_and_navigation.cpp',
    dependencies: page_and_navigation_dep,
    build_by_default: false,
)
test('page_and_navigation', page_and_navigation_test)

theme_and_resources_test = executable(
    'theme_and_resources_test',
    'theme_and_resources.cpp',
    cpp_args: [
        '-DNANDINA_EXAMPLE_ASSETS_DIR="' + theme_and_resources_assets_dir + '"',
    ],
    dependencies: theme_and_resources_dep,
    build_by_default: false,
)
test('theme_and_resources', theme_and_resources_test)
