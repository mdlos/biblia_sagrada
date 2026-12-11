plugin_name = 'dictionary'
plugin_dir = plugins_install_dir / plugin_name

dictionary_resources = gnome.compile_resources(
  'dictionary-resources',
  'dictionary.gresource.xml',
  c_name: 'plugin_dictionary',
)

shared_module(
  plugin_name,
  [
    'dictionary-window.c',
    'dictionary-plugin.c',
    dictionary_resources,
  ],
  dependencies: [
    config_dep,
    libbible_dep,
    dependency_gtk,
    dependency_adwaita,
    dependency_libpeas,
    dependency_gda,
    dependency_libgorm,
  ],
  c_args: gda_compat_flags,
  include_directories: include_directories('../../src'),
  install: true,
  install_dir: plugin_dir,
)

install_data(
  'dictionary.plugin',
  install_dir: plugin_dir,
)

