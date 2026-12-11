incdir = [include_directories('../'), '.']


lib_widgets          = static_library('bible-widgets',
                                      'bible-expander-note.c',
                                      'bible-tabpage-noteverse.c',
                                      dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)

lib_users            = static_library('users', 'users/bible-author-form.c', 'users/bible-author-form.h', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)

lib_history           = static_library('bible-history', 'bible-history.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)
lib_dialog            = static_library('dialog', 'bible-dialog-notes.c', 'bible-dialog-tags.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)
lib_verses_carousel   = static_library('verses-carousel', 'bible-verses-carousel.c', 'bible-verses-slyde.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)
lib_card              = static_library('verses-card', 'bible-card.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)
lib_search            = static_library('verses-search', 'bible-search.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)
lib_audiobook         = static_library('audiobook', 'bible-audio-book.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)

lib_preferences       = static_library('bible-preferences', 'bible-preferences.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)

lib_app      = static_library('app', 'bible-application.c', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)
lib_window   = static_library('window', 'bible-window.c', dependencies: bible_deps + [dependency_libgson], include_directories : incdir, c_args: gda_compat_flags)
lib_ie       = static_library('ie', 'import_export/bible-import-export.c', 'import_export/bible-import-export.h', 'import_export/bible-import-page-form-zefania.c', 'import_export/bible-import-page-form-zefania.h', dependencies: bible_deps, include_directories : incdir, c_args: gda_compat_flags)

modules_dep += [
  lib_widgets,
  lib_dialog,
  lib_history,
  lib_users,
  lib_card,
  lib_search,
  lib_preferences,
  lib_audiobook,
  lib_verses_carousel,
  lib_ie,
  lib_app,
  lib_window
]
