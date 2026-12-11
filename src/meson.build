bible_sources = []

gda_compat_flags = cc.get_supported_arguments([
  '-Wno-error=strict-prototypes'
])

bible_base_deps = [
  dependency_glib,
  dependency_gtk,
  dependency_adwaita,
  dependency_webkit,
  dependency_libgorm,
  dependency_gda,
  dependency_gstreamer,
  dependency_libpeas,
]

modules_dep = []


subdir('appdata')

if host_machine.system() != 'android'

bible_sources += gnome.gdbus_codegen(
  'bible-shell-search-provider-generated',
  shell_search_provider_dbus_interfaces,
  interface_prefix: 'org.gnome.',# Remove Default prefix
         namespace: 'Bible'
)

endif

bible_generated_headers = []
foreach f : bible_sources
  if f.full_path().endswith('.h')
    bible_generated_headers += f
  endif
endforeach

libbible_generated_sources_dep = declare_dependency(
  sources: bible_generated_headers,
)
bible_deps = bible_base_deps + [libbible_generated_sources_dep]

subdir('tools')
subdir('models')
subdir('gui')

# Cria a DLL/SO compartilhada com todo o código de tools, models e gui
bible_core_lib = shared_library(
  'biblecore',
  bible_sources,
  link_whole: modules_dep,
  dependencies: bible_base_deps,
  c_args: gda_compat_flags,
  install: true,
)
# Cria a dependência que será usada tanto pelo .exe quanto pelos plugins
libbible_dep = declare_dependency(
  link_with: bible_core_lib,
  include_directories: include_directories('.'),
  dependencies: bible_base_deps + [libbible_generated_sources_dep],
)

executable('bible', 'main.c',
  dependencies: [libbible_dep],
       install: true,
#     link_with: modules_dep,
        c_args: gda_compat_flags,
  export_dynamic: true,
   win_subsystem: 'windows',
android_exe_type: 'application'
)
