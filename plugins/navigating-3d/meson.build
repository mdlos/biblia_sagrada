shared_module('navigating-3d',
  'navigating-3d-plugin.c',
  dependencies: [libbible_dep],
  install: true,
  install_dir: join_paths(get_option('libdir'), 'bible', 'plugins')
)

install_data('navigating-3d.plugin',
  install_dir: join_paths(get_option('libdir'), 'bible', 'plugins')
)

install_subdir('.',
  install_dir: join_paths(get_option('datadir'), 'bible', 'plugins', 'navigating-3d'),
  exclude_files: ['meson.build', 'navigating-3d-plugin.c', 'navigating-3d.plugin']
)
