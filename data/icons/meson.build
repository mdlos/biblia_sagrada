application_id = 'org.temple.Bible'

scalable_dir = 'hicolor' / 'scalable' / 'apps'
install_data(
  scalable_dir / ('@0@.svg').format(application_id),
  install_dir: get_option('datadir') / 'icons' / scalable_dir
)

mime_dir = 'hicolor' / 'scalable' / 'mimetypes'
install_data(
  mime_dir / 'application-x-bible.svg',
  install_dir: get_option('datadir') / 'icons' / mime_dir
)

install_data(
  mime_dir / 'application-x-bible.svg',
  rename: 'org.temple.Bible.mime.svg',
  install_dir: get_option('datadir') / 'icons' / mime_dir
)

symbolic_dir = 'hicolor' / 'symbolic' / 'apps'
install_data(
  symbolic_dir / ('@0@-symbolic.svg').format(application_id),
  install_dir: get_option('datadir') / 'icons' / symbolic_dir
)
