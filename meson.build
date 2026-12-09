project(
    'AoC-2026',
    'c',
    default_options: {
        'c_std': 'c23',
        'warning_level': '3',
        'werror': true,
        'buildtype': 'debug',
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

deps += dependency(
    'tvec.h',
    allow_fallback: true,
    version: ['>=1.0.0', '<2'],
)

deps += dependency(
    'tmap.h',
    allow_fallback: true,
    version: ['>=1.0.0', '<2'],
)

deps += dependency(
    'tset.h',
    allow_fallback: true,
    version: ['>=1.0.0', '<2'],
)

deps += dependency(
    'tcolored_cio',
    allow_fallback: true,
    version: ['>=1.0.0', '<2'],
)

deps += dependency(
    'tjson',
    allow_fallback: true,
    version: ['>=1.0.1', '<2'],
)

cc = meson.get_compiler('c')

m_dep = cc.find_library('m', required: false)
if m_dep.found()
    deps += m_dep
endif

src_files = []
inc_dirs = []


subdir('src')

compile_flags += [
    '-DPROGRAM_NAME=' + meson.project_name(),
    '-DVERSION_STRING=' + meson.project_version(),
]


executable(
    'aoc',
    src_files,
    dependencies: deps,
    c_args: compile_flags,
    include_directories: inc_dirs,
)
