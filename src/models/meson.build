incdir = [include_directories('../'), '.']

__init__ =  static_library('models', 'models.c',
                           dependencies: bible_deps,
                           include_directories : incdir,
                           c_args: gda_compat_flags)

lib_notes   = static_library('bibleNotes', 'bibleNote.c', 'bibleAuthorNote.c',
		                     	   dependencies: bible_deps,
			                        include_directories : incdir,
			                        c_args: gda_compat_flags)
lib_version   = static_library('bibleVersion', 'bibleVersion.c',
		                     	   dependencies: bible_deps,
			                        include_directories : incdir,
			                        c_args: gda_compat_flags)
lib_book   = static_library('bibleBook', 'bibleBook.c',
											 	    dependencies: bible_deps,
														include_directories : incdir,
														c_args: gda_compat_flags)
lib_verses   = static_library('bibleVerse', 'bibleVerse.c',
		                     	   dependencies: bible_deps,
			                        include_directories : incdir,
			                        c_args: gda_compat_flags)
lib_refs   = static_library('bibleRefs', 'bibleRefs.c',
		                   	   dependencies: bible_deps,
			                      include_directories : incdir,
			                      c_args: gda_compat_flags)
lib_promises   = static_library('biblePromises', 'biblePromises.c','bibleTag.c',
		   	                        dependencies: bible_deps,
			                          include_directories : incdir,
			                          c_args: gda_compat_flags)
lib_marker   = static_library('bibleMark', 'bibleMark.c',
		                     	   dependencies: bible_deps,
			                        include_directories : incdir,
			                        c_args: gda_compat_flags)
lib_dictionary   = static_library('bibleDictionary', 'bibleDictionary.c',
                                  dependencies: bible_deps,
                                  include_directories : incdir,
                                  c_args: gda_compat_flags)

lib_event   = static_library('bibleEvent', 'bibleEvent.c', 'bibleEventCategory.c', 'bibleEventPerson.c', 'biblePeriod.c', 'biblePeriodCategory.c',
                             dependencies: bible_deps,
                             include_directories : incdir,
                             c_args: gda_compat_flags)

lib_person = static_library('biblePerson', 'biblePerson.c', 'biblePersonFunction.c',
                            dependencies: bible_deps,
                            include_directories : incdir,
                            c_args: gda_compat_flags)

lib_quiz  = static_library('quiz', 'quizMedal.c', 'quizQuestion.c', 'quizOption.c', 'quizPunctuation.c',
                           dependencies: bible_deps,
                           include_directories : incdir,
                           c_args: gda_compat_flags)

modules_dep += [
  lib_version,
  lib_notes,
  lib_book,
  lib_verses,
  lib_refs,
  lib_marker,
  lib_promises,
  lib_dictionary,
  lib_event,
  lib_person,
  lib_quiz,
  __init__
]
