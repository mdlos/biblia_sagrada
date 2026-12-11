incdir = [include_directories('../'), '.']

lib_plugin = static_library('libplugin', 'bible-module-plugin.c',
				                    dependencies: bible_deps,
				                    include_directories : incdir,
				                    c_args: gda_compat_flags)

lib_database   = static_library('database', 'database.c',
				dependencies: bible_deps,
				include_directories : incdir,
				c_args: gda_compat_flags)

lib_tools = static_library('bible-tools', 'locale.c', 'tools_ie_zip.c',
			   dependencies: bible_deps+[dependency_libzip,dependency_libxml],
			   include_directories : incdir,
			   c_args: gda_compat_flags)

lib_zefania   = static_library('zefania', 'xml-zefania.c',
				                       dependencies: bible_deps,
				                       include_directories : incdir,
				                       c_args: gda_compat_flags)

modules_dep += [
  lib_tools,
  lib_database,
  lib_zefania,
  lib_plugin
]

if host_machine.system() != 'android'
lib_search_provider = static_library('bible-shell-search-provider', 'bible-shell-search-provider.c',
				dependencies: bible_deps,
				include_directories : incdir,
				c_args: gda_compat_flags)

modules_dep += [lib_search_provider]
endif
