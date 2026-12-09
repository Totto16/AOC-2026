src_files += files('day07.c')

fs = import('fs')

foreach f : ['example_1.txt', 'example_2.txt', 'input.txt', 'examples.json']
    fs.copyfile(f)
endforeach


z3_dep = dependency('z3', required: false)
if z3_dep.found()
    deps += z3_dep
    compile_flags += '-D_AOC_2026_DAY_07_HAVE_Z3'
endif


