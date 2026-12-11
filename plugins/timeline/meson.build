plugin_name = 'timeline'
plugin_dir = plugins_install_dir / plugin_name

timeline_resources = gnome.compile_resources(
  'timeline-resources',
  'timeline.gresource.xml',
  c_name: 'timeline_plugin',
)

shared_module(
  plugin_name,
  [
    'timeline-plugin.c',
    'timeline-widget.c',
    'timeline-window.c',
    timeline_resources,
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
  'timeline.plugin',
  install_dir: plugin_dir,
)
