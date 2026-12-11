libgorm_inc = include_directories('.')

libgorm_sources = [
    'libgorm.c',
    'libgorm.h',
    'gorm/query.c',
    'gorm/query.h',
    'gorm/database.c',
    'gorm/database.h',
    'gorm/meta.c',
    'gorm/meta.h',
    'gorm/models.c',
    'gorm/models.h',
    'gorm/context.c',
    'gorm/context.h',
    'gorm/tools/import_export.c',
    'gorm/tools/import_export.h',
    'gorm/tools/batch.c',
    'gorm/tools/batch.h',
]

libgorm_deps = [
  dependency_glib,
  dependency_gmodule,
  dependency_gtk,
  dependency_adwaita,
  dependency_gda,
]

gda_compat_flags = cc.get_supported_arguments([
  '-Wno-error=strict-prototypes'
])

libgorm_generated_headers = []

libgorm_lib = library(
  'gorm',
  libgorm_sources,# + [resources],
  dependencies: libgorm_deps + [config_dep],
  c_args: ['-Wall', '-DLIBGORM_COMPILATION']+gda_compat_flags,
  #vs_module_defs: 'libgorm.def',
  install: true,
)

dependency_libgorm = declare_dependency(
  include_directories: libgorm_inc,
  link_with: libgorm_lib,
  dependencies: libgorm_deps,
  sources: libgorm_generated_headers,
)
