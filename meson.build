project('langer',
        'c',
        default_options: ['warning_level=1',
                          'buildtype=release'],

       )

cc = meson.get_compiler('c')

# ---------------------------------------------------------------- LLVM
llvm_config = find_program('llvm-config')

llvm_cflags = run_command(
  llvm_config, '--cflags',
  check: true,
).stdout().strip().split()

llvm_ldflags = run_command(
  llvm_config, '--ldflags',
  check: true,
).stdout().strip().split()

# The Makefile used plain `--libs` (all components). If the tests need more
# than `core`, change this (e.g. add 'analysis', 'native', ...) or drop 'core'.
llvm_libs = run_command(
  llvm_config, '--libs', 'core',
  check: true,
).stdout().strip().split()

llvm_system_libs = run_command(
  llvm_config, '--system-libs',
  check: true,
).stdout().strip().split()

common_c_args = ['-Wall', '-pedantic'] + llvm_cflags
common_link_args = llvm_ldflags + llvm_libs + llvm_system_libs

# ------------------------------------------------------------- Sources
# Everything except main.c, so it can be shared with the test binary.
lib_src = files(
  'src/lexer.c',
  'src/llvm_slice.c',
  'src/llvm_string.c',
  'src/llvm.c',
  'src/parser.c',
  'src/symbol_table.c',
  'src/type_resolver.c',
  'src/utils.c',
  'include/sb.c',
)

main_src = files('src/main.c')

if get_option('buildtype') == 'release'
    common_c_args += ['-DSILENT']
endif

# ------------------------------------------------------------ Compiler
langer = executable('langer',
  main_src + lib_src,
  c_args: common_c_args,
  link_args: common_link_args,
  install: false,
)

# --------------------------------------------------------------- Tests
# Equivalent of the Makefile's `test` (silent) and `verbose` targets.
#   meson test -C build                 -> run the suites
#   meson test -C build --verbose       -> show the suite output
#
# The suites print their own progress, so -DSILENT is always on here: the
# compiler's debug_log() chatter would otherwise bury the results.
test_c_args = common_c_args
if not test_c_args.contains('-DSILENT')
  test_c_args += ['-DSILENT']
endif

test_deps = [
  cc.find_library('m'),
  cc.find_library('rt', required: false), # librt doesn't exist on macOS
]

# tests.c #includes the per-module suites, so it is the only source listed.
tests_exe = executable('tests',
  files('tests/tests.c') + lib_src,
  c_args: test_c_args,
  link_args: common_link_args,
  dependencies: test_deps,
  build_by_default: false,   # only built when running `meson test`
)

test('lexer', tests_exe, args: ['lexer'], workdir: meson.project_source_root())
test('parser', tests_exe, args: ['parser'], workdir: meson.project_source_root())
test('symbol_table', tests_exe, args: ['symbol_table'],
  workdir: meson.project_source_root())
test('llvm', tests_exe, args: ['llvm'],
  workdir: meson.project_source_root())
