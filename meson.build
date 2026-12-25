project('singularity-formula', 'c',
  version: '0.1.0',
  meson_version: '>= 0.59.0'
)

i18n = import('i18n')
add_project_arguments('-DGETTEXT_PACKAGE="singularity-formula"', language: 'c')
subdir('po')

foundation_binary = get_option('foundation_binary')

if get_option('legacy_vala')
  add_languages('vala', native: false)
  add_project_arguments('-w', language: 'c')
  add_project_arguments(['--vapidir', meson.current_source_dir() / 'legacy' / 'vapi'], language: 'vala')

  cc          = meson.get_compiler('c')
  gee_dep     = dependency('gee-0.8')
  gio_dep     = dependency('gio-2.0')
  xml_dep     = dependency('libxml-2.0')
  zlib_dep    = dependency('zlib')
  cairo_dep   = dependency('cairo')
  cairoft_dep = dependency('cairo-ft')
  hb_dep      = dependency('harfbuzz')
  ft_dep      = dependency('freetype2')
  fc_dep      = dependency('fontconfig')
  math_dep    = cc.find_library('m')

  core_deps = [gee_dep, gio_dep, xml_dep, zlib_dep, cairo_dep, cairoft_dep, hb_dep, ft_dep, fc_dep, math_dep]
  core_args = ['--pkg', 'zlib']

  gtk_dep = dependency('sit-1')
  libsingularity_dep = dependency('singularity-1.0',
    fallback: ['libsingularity', 'libsingularity_dep']
  )

  if not meson.is_subproject() and libsingularity_dep.type_name() == 'internal'
    libsingularity_vapi_dir = join_paths(meson.project_build_root(), 'subprojects', 'libsingularity')
    add_project_arguments(['--vapidir=' + libsingularity_vapi_dir], language: 'vala')
  endif

  core = files(
    'legacy/src/model/node.vala',
    'legacy/src/model/symbols.vala',
    'legacy/src/model/unimath.vala',
    'legacy/src/model/fences.vala',
    'legacy/src/model/document.vala',
    'legacy/src/model/editor.vala',
    'legacy/src/model/gallery.vala',
    'legacy/src/syntax/latex_parser.vala',
    'legacy/src/syntax/latex_writer.vala',
    'legacy/src/syntax/mathml_writer.vala',
    'legacy/src/syntax/mathml_reader.vala',
    'legacy/src/syntax/unicodemath.vala',
    'legacy/src/syntax/starmath.vala',
    'legacy/src/layout/mathfont.vala',
    'legacy/src/layout/box.vala',
    'legacy/src/layout/layout.vala',
    'legacy/src/layout/render.vala',
    'legacy/src/io/zip.vala',
    'legacy/src/io/formats.vala',
    'legacy/src/io/word.vala',
    'legacy/src/io/cli.vala',
    'legacy/src/ink/ink.vala',
    'legacy/src/ink/recognizer.vala',
    'legacy/src/ink/structure.vala',
  )

  foreach t : ['latex', 'mathml', 'unicodemath', 'layout', 'editor', 'io', 'omml', 'ink', 'features']
    exe = executable('formula-' + t + '-test',
      core + files('legacy/tests/harness.vala', 'legacy/tests/' + t + '_test.vala'),
      dependencies: core_deps + [gtk_dep, libsingularity_dep],
      vala_args: core_args,
    )
    test(t, exe, env: ['FORMULA_FIXTURES=' + meson.current_source_dir() / 'legacy' / 'tests' / 'fixtures'])
  endforeach

  ui = files(
    'legacy/src/ui/history.vala',
    'legacy/src/ui/preview.vala',
    'legacy/src/ui/canvas.vala',
    'legacy/src/ui/palette.vala',
    'legacy/src/ui/cloud_actions.vala',
    'legacy/src/ui/collab.vala',
    'legacy/src/ui/print_source.vala',
    'legacy/src/ui/ink_view.vala',
    'legacy/src/ui/autocorrect_view.vala',
    'legacy/src/ui/window.vala',
    'legacy/src/ui/app.vala',
    'legacy/src/ui/agent_intents.vala',
  )

  formula_exe = executable('singularity-formula',
    core + ui,
    dependencies: core_deps + [gtk_dep, libsingularity_dep, dependency('pangocairo')],
    vala_args: core_args,
    install: true
  )

  helper_test = executable('formula-helper-test',
    core + files('legacy/tests/harness.vala', 'legacy/tests/helper_test.vala'),
    dependencies: core_deps + [gtk_dep, libsingularity_dep],
    vala_args: core_args,
  )
  test('helper', helper_test,
    depends: formula_exe,
    env: ['FORMULA_FIXTURES=' + meson.current_source_dir() / 'legacy' / 'tests' / 'fixtures', 'SINGULARITY_EQUATION_HELPER=' + formula_exe.full_path()],
    timeout: 120,
  )
elif foundation_binary == ''
  foundationc = find_program('foundationc')
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'singularity-formula', check: true)
  custom_target('singularity-formula',
    output: 'singularity-formula',
    command: [foundationc, 'build', meson.current_source_dir() / 'singularity-formula',
              '--backend', 'llvm', '--native-link', 'sinty-system-core', '-o', '@OUTPUT@'],
    build_always_stale: true,
    build_by_default: true,
    install: true,
    install_dir: get_option('bindir')
  )
else
  install_data(foundation_binary,
    rename: 'singularity-formula',
    install_mode: 'rwxr-xr-x',
    install_dir: get_option('bindir')
  )
endif

install_data('data/dev.sinty.formula.desktop',
  install_dir: get_option('datadir') / 'applications'
)
install_data('data/dev.sinty.formula.gschema.xml',
  install_dir: get_option('datadir') / 'glib-2.0' / 'schemas'
)
install_data('data/dev.sinty.formula.json',
  install_dir: get_option('datadir') / 'singularity' / 'app-settings'
)
install_data('data/dev.sinty.formula.open.ini',
  install_dir: get_option('datadir') / 'singularity' / 'files-actions'
)
install_data('data/icons/dev.sinty.formula.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
)

iride = find_program('iride', required: get_option('iride'))
if iride.found()
  custom_target('iride-icon',
    input: 'data/icons/iride/iride.json',
    output: 'dev.sinty.formula.iride',
    depend_files: files(
      'data/icons/iride/layers/000.svg',
      'data/icons/iride/layers/001.svg',
      'data/icons/iride/layers/002.svg',
      'data/icons/iride/layers/003.svg',
      'data/icons/iride/layers/004.svg',
      'data/icons/iride/layers/005.svg',
      'data/icons/iride/layers/006.svg',
      'data/icons/iride/layers/007.svg',
      'data/icons/iride/layers/008.svg',
      'data/icons/iride/layers/009.svg',
      'data/icons/iride/layers/010.svg',
    ),
    command: [iride, 'build', meson.current_source_dir() / 'data' / 'icons' / 'iride', '@OUTPUT@'],
    install: true,
    install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
  )
endif

install_data('data/capabilities/dev.sinty.Collab.Formula1.ini',
  install_dir: get_option('datadir') / 'singularity' / 'capabilities')

service_conf = configuration_data()
service_conf.set('bindir', get_option('prefix') / get_option('bindir'))
configure_file(
  input: 'data/dev.sinty.formula.service.in',
  output: 'dev.sinty.formula.service',
  configuration: service_conf,
  install: true,
  install_dir: get_option('datadir') / 'dbus-1' / 'services'
)

install_subdir('guide/C',
  install_dir: get_option('datadir') / 'singularity' / 'help'
)
