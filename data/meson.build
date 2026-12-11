desktop_file = i18n.merge_file(
        input: 'org.temple.Bible.desktop.in',
       output: 'org.temple.Bible.desktop',
         type: 'desktop',
       po_dir: '../po',
      install: true,
  install_dir: get_option('datadir') / 'applications'
)

desktop_utils = find_program('desktop-file-validate', required: false)
if desktop_utils.found()
  test('Validate desktop file', desktop_utils, args: [desktop_file])
endif

appstream_file = i18n.merge_file(
        input: 'org.temple.Bible.metainfo.xml.in',
       output: 'org.temple.Bible.metainfo.xml',
       po_dir: '../po',
      install: true,
  install_dir: get_option('datadir') / 'metainfo'
)

appstreamcli = find_program('appstreamcli', required: false, disabler: true)
test('Validate appstream file', appstreamcli,
     args: ['validate', '--no-net', '--explain', appstream_file])

install_data('org.temple.Bible.gschema.xml',
  install_dir: get_option('datadir') / 'glib-2.0' / 'schemas'
)

compile_schemas = find_program('glib-compile-schemas', required: false, disabler: true)
test('Validate schema file',
     compile_schemas,
     args: ['--strict', '--dry-run', meson.current_source_dir()])

if not is_android

# GNOME Shell search provider
search_provider_conf = configuration_data()
search_provider_conf.set('appid', application_id)
#search_provider_conf.set('icon', application_id)
configure_file(
  configuration: search_provider_conf,
  input: files('org.temple.Bible.search-provider.ini.in'),
  install_dir: app_datadir / 'gnome-shell' / 'search-providers',
  output: '@0@.search-provider.ini'.format(application_id)
)

# DBus service files
service_conf = configuration_data()
service_conf.set('bindir', get_option('prefix') / get_option('bindir'))
configure_file(
  input: 'org.temple.Bible.service.in',
  output: 'org.temple.Bible.service',
  configuration: service_conf,
  install_dir: get_option('datadir') / 'dbus-1' / 'services'
)

shell_search_provider_dbus_interfaces = files('shell-search-provider-dbus-interfaces.xml')

endif

mime_file = i18n.merge_file(
        input: 'org.temple.Bible.mime.xml.in',
       output: 'org.temple.Bible.mime.xml',
       po_dir: '../po',
      install: true,
  install_dir: get_option('datadir') / 'mime' / 'packages'
)

subdir('icons')
subdir('database')

install_subdir('tts', install_dir: join_paths(get_option('datadir'), 'bible'))
