project('bible', 'c',
          version: '0.3.0',
    meson_version: '>= 1.8.0',
  default_options: [ 'warning_level=2', 'werror=false', 'c_std=gnu11', ],
)

i18n = import('i18n')
gnome = import('gnome')
cc = meson.get_compiler('c')

build_root = meson.project_build_root()
source_root = meson.current_source_dir()

#
# DEFAULTS
#
app_prefix = get_option('prefix')
app_bindir = app_prefix / get_option('bindir')
app_localedir = app_prefix / get_option('localedir')
app_datadir = app_prefix / get_option('datadir')
app_pkgdatadir = app_datadir / meson.project_name()
app_schemadir = app_datadir / 'glib-2.0' / 'schemas'

app_datadir2 = join_paths(get_option('datadir'), meson.project_name())
application_id = 'org.temple.Bible'

data_dir = join_paths(source_root, 'data')
data_build_dir = join_paths(meson.project_build_root(), 'data')

#
# DEPENDENCYS
#
dependency_gstreamer = dependency('gstreamer-1.0', version : '>=1.16.0')
dependency_gtk      = dependency('gtk4')
dependency_adwaita  = dependency('libadwaita-1', version: '>= 1.4')
dependency_webkit   = dependency('webkitgtk-6.0', required:false)
dependency_libgson  = dependency('json-glib-1.0', required:false)
dependency_glib     = dependency('glib-2.0')
dependency_gmodule  = dependency('gmodule-2.0')
dependency_gda      = dependency('libgda-6.0')
dependency_libzip   = dependency('libzip')
dependency_libgorm  = dependency('libgorm-0.1', required:false)
dependency_libxml   = dependency('libxml-2.0')
dependency_libpeas  = dependency('libpeas-2')

config_h = configuration_data()
config_h.set_quoted('APPLICATION_ID', application_id)
config_h.set_quoted('APPLICATION_PATH', '/org/temple/Bible/')
config_h.set_quoted('PACKAGE_VERSION', meson.project_version())
config_h.set_quoted('GETTEXT_PACKAGE', 'bible')

is_android = host_machine.system() == 'android'
is_windows = host_machine.system() == 'windows'

if is_android
  config_h.set('IS_ANDROID', 1)
endif

if is_windows
  config_h.set_quoted('LOCALEDIR', get_option('localedir'))
  config_h.set_quoted('APPLICATION_DATADIR', 'share' / meson.project_name() )
  config_h.set_quoted('APPLICATION_LIBDIR', get_option('libdir') / meson.project_name() )
  config_h.set_quoted('APPLICATION_PLUGINDIR', get_option('libdir') / meson.project_name() / 'plugins' )
else
  config_h.set_quoted('LOCALEDIR', get_option('prefix') / get_option('localedir'))
  config_h.set_quoted('APPLICATION_DATADIR', app_pkgdatadir )
  config_h.set_quoted('APPLICATION_LIBDIR', app_prefix / get_option('libdir') / meson.project_name() )
  config_h.set_quoted('APPLICATION_PLUGINDIR', app_prefix / get_option('libdir') / meson.project_name() / 'plugins' )
endif

config_h.set10('HAVE_WEBKIT', dependency_webkit.found())
config_h.set10('HAVE_GSON', dependency_libgson.found())

config_f   = configure_file(output: 'config.h', configuration: config_h)
config_inc = include_directories('.')
config_dep = declare_dependency(
    sources: [config_f],
    include_directories: config_inc,
)
add_project_arguments(['-I' + meson.project_build_root()], language: 'c')

project_c_args = []
test_c_args = [
  '-Wcast-align',
  '-Wdeclaration-after-statement',
  '-Werror=address',
  '-Werror=array-bounds',
  '-Werror=empty-body',
  '-Werror=implicit',
  '-Werror=implicit-function-declaration',
  '-Werror=incompatible-pointer-types',
  '-Werror=init-self',
  '-Werror=int-conversion',
  '-Werror=int-to-pointer-cast',
  '-Werror=main',
  '-Werror=misleading-indentation',
  '-Werror=missing-braces',
  '-Werror=missing-include-dirs',
  '-Werror=nonnull',
  '-Werror=overflow',
  '-Werror=parenthesis',
  '-Werror=pointer-arith',
  '-Werror=pointer-to-int-cast',
  '-Werror=redundant-decls',
  '-Werror=return-type',
  '-Werror=sequence-point',
  '-Werror=shadow',
  '-Werror=strict-prototypes',
  '-Werror=trigraphs',
  '-Werror=undef',
  '-Werror=write-strings',
  '-Wformat-nonliteral',
  '-Wignored-qualifiers',
  '-Wimplicit-function-declaration',
  '-Wlogical-op',
  '-Wmissing-declarations',
  '-Wmissing-format-attribute',
  '-Wmissing-include-dirs',
  '-Wmissing-noreturn',
  '-Wnested-externs',
  '-Wno-cast-function-type',
  '-Wno-dangling-pointer',
  '-Wno-missing-field-initializers',
  '-Wno-sign-compare',
  '-Wno-unused-parameter',
  '-Wold-style-definition',
  '-Wpointer-arith',
  '-Wredundant-decls',
  '-Wstrict-prototypes',
  '-Wswitch-default',
  '-Wswitch-enum',
  '-Wundef',
  '-Wuninitialized',
  '-Wunused',
  '-fno-strict-aliasing',
  ['-Werror=format-security', '-Werror=format=2'],
]
if get_option('buildtype') != 'plain'
  test_c_args += '-fstack-protector-strong'
endif
foreach arg: test_c_args
  if cc.has_multi_arguments(arg)
    project_c_args += arg
  endif
endforeach
add_project_arguments(project_c_args, language: 'c')

# Follow the file extensions used by GLib for modules
# https://developer.gnome.org/glib/stable/glib-Dynamic-Loading-of-Modules.html#G-MODULE-SUFFIX:CAPS
if host_machine.system() == 'windows'
  g_module_suffix = 'dll'
else
  g_module_suffix = 'so'
endif

subdir('po')
subdir('data')

if host_machine.system() == 'linux'
  subdir('docs')
endif

if not dependency_libgorm.found ()
  message('Using LibGORM locally')
  subdir('lib')
endif

subdir('src')
subdir('plugins')

gnome.post_install(
     glib_compile_schemas: true,
    gtk_update_icon_cache: true,
  update_desktop_database: true,
     update_mime_database: true,
)

if build_machine.system() == 'windows' and get_option('buildtype') == 'release'
    meson.add_install_script('build-aux/windows-bundler.sh')
endif
