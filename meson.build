project(
    'nandina-examples',
    'cpp',
    version: '0.1.0',
    default_options: ['cpp_std=c++26'],
)

nandina_subproject = subproject(
    'nandina',
    default_options: ['build_tests=false', 'physics2d=disabled'],
)
nandina_dep = nandina_subproject.get_variable('nandina_dep')

subdir('examples')
subdir('getting_started')