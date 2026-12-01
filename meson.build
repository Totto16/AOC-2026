project(
    'AoC-2026',
    'cpp',
    default_options: {
        'c_std': 'c23',
        'warning_level': '3',
        'werror': true,
    },
    version: '1.0.0',
    meson_version: '>=1.2.0',
)


deps = []
compile_flags = []


deps += dependency(
    'tstr.h',
    allow_fallback: true,
    default_options: {
        'static_string_modification_behavior': 'error',
    },
    version: ['>=1.0.0', '<2'],
)


src_files = []
header_files = []
inc_dirs = []


subdir('src')

compile_flags += [
    '-DPROGRAM_NAME=' + meson.project_name(),
    '-DVERSION_STRING=' + meson.project_version(),
]

executable(
    'aoc',
    src_files,
    header_files,
    dependencies: deps,
    cpp_args: compile_flags,
    include_directories: inc_dirs,
)
