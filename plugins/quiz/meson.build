plugin_name = 'quiz'
plugin_dir = plugins_install_dir / plugin_name

quiz_resources = gnome.compile_resources(
  'quiz-resources',
  'quiz.gresource.xml',
  c_name: 'quiz_plugin',
)

shared_module(
  plugin_name,
  [
    'quiz-plugin.c',
    'quiz-window.c',
    'quiz-card.c',
    quiz_resources,
  ],
  dependencies: [
    config_dep,
    libbible_dep,
    dependency_gtk,
    dependency_adwaita,
    dependency_libpeas,
    dependency_libgorm,
    dependency_gda,
  ],
  c_args: gda_compat_flags,
  include_directories: include_directories('../../src'),
  install: true,
  install_dir: plugin_dir,
)

install_data(
  'quiz.plugin',
  install_dir: plugin_dir,
)
