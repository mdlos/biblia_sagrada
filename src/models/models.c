#include "models.h"

#include <glib.h>

void
bible_init (void)
{
  g_type_ensure (BIBLE_TYPE_DICTIONARY);
  g_type_ensure (BIBLE_TYPE_PERIOD);
  g_type_ensure (BIBLE_TYPE_EVENT);
  g_type_ensure (BIBLE_TYPE_PERSON_FUNCTION);
  g_type_ensure (BIBLE_TYPE_PERIOD_CATEGORY);
  g_type_ensure (BIBLE_TYPE_EVENT_CATEGORY);

  g_type_ensure (QUIZ_TYPE_MEDAL);
  g_type_ensure (QUIZ_TYPE_OPTION);
  g_type_ensure (QUIZ_TYPE_QUESTION);
  g_type_ensure (QUIZ_TYPE_PUNCTUATION);
}
