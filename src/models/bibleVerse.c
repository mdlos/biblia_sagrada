/* bibleVerse.c
 *
 * Copyright 2026 https://gitlab.com
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 */

#include "config.h"

#include <glib.h>
#include <gorm/models.h>
#include <gorm/query.h>
#include <gorm/context.h>

#include "bibleVerse.h"
#include "bibleVersion.h"

#include "../tools/tools_locale.h"

struct _Verse {
  GOrmModels parent_instance;

  guint id;
  gchar *locale;
  guint bNumber; /* Book Number */
  guint cNumber; /* Chapter Number */
  guint vNumber; /* Verse Number */
  gchar *vText; /* Verse Text */
  guint version_id; /* Version id */

  Book *book;
};
enum {
  PROP_0,
  PROP_ID,
  PROP_LOCALE,
  PROP_BNUMBER,
  PROP_CNUMBER,
  PROP_VNUMBER,
  PROP_VTEXT,
  PROP_VERSION,
  N_PROPERTIES
};

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

G_DEFINE_FINAL_TYPE (Verse, bible_verse, G_ORM_TYPE_MODELS)

static void
bible_verse_init (Verse *self)
{
  self->id = 0;
  self->locale = NULL;
  self->bNumber = 0;
  self->cNumber = 0;
  self->vNumber = 0;
  self->vText = NULL;
  self->version_id = 0;

  self->book = NULL;

  g_orm_models_set_pk (G_ORM_MODELS(self), "id");
  g_orm_models_set_table_name (G_ORM_MODELS(self), "bible");
}

static void
bible_verse_set_property (GObject *object, guint property_id, const GValue *value, GParamSpec *pspec)
{
  Verse *self = BIBLE_VERSE (object);

  switch (property_id)
    {
    case PROP_ID:
      self->id = g_value_get_uint (value);
      break;
    case PROP_LOCALE:
      g_free (self->locale);
      self->locale = g_value_dup_string (value);
      break;
    case PROP_BNUMBER:
      self->bNumber = g_value_get_uint (value);
      break;
    case PROP_CNUMBER:
      self->cNumber = g_value_get_uint (value);
      break;
    case PROP_VNUMBER:
      self->vNumber = g_value_get_uint (value);
      break;
    case PROP_VTEXT:
      g_free (self->vText);
      self->vText = g_value_dup_string (value);
      break;
    case PROP_VERSION:
      self->version_id = g_value_get_uint (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_verse_get_property (GObject *object, guint property_id, GValue *value, GParamSpec *pspec)
{
  Verse *self = BIBLE_VERSE (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_LOCALE:
      g_value_set_string (value, self->locale);
      break;
    case PROP_BNUMBER:
      g_value_set_uint (value, self->bNumber);
      break;
    case PROP_CNUMBER:
      g_value_set_uint (value, self->cNumber);
      break;
    case PROP_VNUMBER:
      g_value_set_uint (value, self->vNumber);
      break;
    case PROP_VTEXT:
      g_value_set_string (value, self->vText);
      break;
    case PROP_VERSION:
      g_value_set_uint (value, self->version_id);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_verse_finalize (GObject *object)
{
  Verse *self = BIBLE_VERSE (object);

  g_free (self->locale);
  g_free (self->vText);

  if (self->book!=NULL)
    g_object_unref (self->book);

  G_OBJECT_CLASS (bible_verse_parent_class)->finalize (object);
}

static void
bible_verse_class_init (VerseClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  g_orm_models_class_set_table_name (models_class, "bible");

  object_class->set_property = bible_verse_set_property;
  object_class->get_property = bible_verse_get_property;
  object_class->finalize     = bible_verse_finalize;

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "ID do Versículo", 0, G_MAXUINT, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Idioma", NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_BNUMBER] =
    g_param_spec_uint ("bNumber", "Book Number", "Número do Livro", 0, G_MAXUINT, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_CNUMBER] =
    g_param_spec_uint ("cNumber", "Chapter Number", "Número do Capítulo", 0, G_MAXUINT, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_VNUMBER] =
    g_param_spec_uint ("vNumber", "Verse Number", "Número do Versículo", 0, G_MAXUINT, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_VTEXT] =
    g_param_spec_string ("vText", "Verse Text", "Texto do Versículo", NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_VERSION] =
    g_param_spec_uint ("version_id", "Version ID", "ID da Versão", 0, G_MAXUINT, 0, G_PARAM_READWRITE | G_PARAM_STATIC_NICK | G_PARAM_STATIC_BLURB);

  g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);
}

Verse *
bible_verse_new (void)
{
  return g_object_new (BIBLE_TYPE_VERSE, NULL);
}

Verse *
bible_verse_new_with_data (gchar* locale, guint bNumber, guint cNumber, guint vNumber, GOrmContext *context, GError **error)
{
  GOrmQuery *query = g_orm_query_new ();
  GPtrArray *res;

  GValue locale_value = G_VALUE_INIT;
  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;
  GValue vNumber_value = G_VALUE_INIT;

  g_orm_query_set_limit (query, 1);

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string(&locale_value, locale);
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_value_init(&cNumber_value, G_TYPE_INT);
  g_value_set_int(&cNumber_value, cNumber);
  query = g_orm_query_filter (query, "cNumber","=", &cNumber_value, NULL);

  g_value_init(&vNumber_value, G_TYPE_INT);
  g_value_set_int(&vNumber_value, vNumber);
  query = g_orm_query_filter (query, "vNumber","=", &vNumber_value, NULL);

  res = g_orm_models_filter (BIBLE_TYPE_VERSE, query, error, context);

  g_value_unset(&locale_value);
  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);
  g_value_unset(&vNumber_value);

  if (error && *error){
    return NULL;
  }

  if (res->len < 1){
    return NULL;
  }

  return BIBLE_VERSE (g_ptr_array_index (res, 0));
}

Verse *
bible_verse_new_with_data_version (guint version_id, guint bNumber, guint cNumber, guint vNumber, GOrmContext *context, GError **error)
{
  GOrmQuery *query = g_orm_query_new ();
  GPtrArray *res;

  GValue version_value = G_VALUE_INIT;
  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;
  GValue vNumber_value = G_VALUE_INIT;

  g_orm_query_set_limit (query, 1);

  g_value_init(&version_value, G_TYPE_INT);
  g_value_set_int(&version_value, version_id);
  query = g_orm_query_filter (query, "version_id","=", &version_value, NULL);

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_value_init(&cNumber_value, G_TYPE_INT);
  g_value_set_int(&cNumber_value, cNumber);
  query = g_orm_query_filter (query, "cNumber","=", &cNumber_value, NULL);

  g_value_init(&vNumber_value, G_TYPE_INT);
  g_value_set_int(&vNumber_value, vNumber);
  query = g_orm_query_filter (query, "vNumber","=", &vNumber_value, NULL);

  res = g_orm_models_filter (BIBLE_TYPE_VERSE, query, error, context);

  g_value_unset(&version_value);
  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);
  g_value_unset(&vNumber_value);

  if (error && *error){
    return NULL;
  }

  if (res->len < 1){
    return NULL;
  }

  return BIBLE_VERSE (g_ptr_array_index (res, 0));
}

guint
bible_verse_get_id (Verse *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSE (self), 0);
  return self->id;
}

void
bible_verse_set_id (Verse *self, guint id)
{
  g_return_if_fail (BIBLE_IS_VERSE (self));
  g_object_set (self, "id", id, NULL);
}

const gchar *
bible_verse_get_locale (Verse *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSE (self), NULL);
  return self->locale; // Retorna "const" para proteger a string interna
}

void
bible_verse_set_locale (Verse *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_VERSE (self));
  g_object_set (self, "locale", locale, NULL);
}

guint
bible_verse_get_bNumber (Verse *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSE (self), 0);
  return self->bNumber;
}

void
bible_verse_set_bNumber (Verse *self, guint b_number)
{
  g_return_if_fail (BIBLE_IS_VERSE (self));
  g_object_set (self, "bNumber", b_number, NULL);
}

guint
bible_verse_get_cNumber (Verse *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSE (self), 0);
  return self->cNumber;
}

void
bible_verse_set_cNumber (Verse *self, guint c_number)
{
  g_return_if_fail (BIBLE_IS_VERSE (self));
  g_object_set (self, "cNumber", c_number, NULL);
}

guint
bible_verse_get_vNumber (Verse *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSE (self), 0);
  return self->vNumber;
}

void
bible_verse_set_vNumber (Verse *self, guint v_number)
{
  g_return_if_fail (BIBLE_IS_VERSE (self));
  g_object_set (self, "vNumber", v_number, NULL);
}

const gchar *
bible_verse_get_vText (Verse *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSE (self), NULL);
  return self->vText;
}

void
bible_verse_set_vText (Verse *self, const gchar *v_text)
{
  g_return_if_fail (BIBLE_IS_VERSE (self));
  g_object_set (self, "vText", v_text, NULL);
}

guint
bible_verse_get_version_id (Verse *self)
{
  g_return_val_if_fail (BIBLE_IS_VERSE (self), 0);
  return self->version_id;
}

void
bible_verse_set_version_id (Verse *self, guint version_id)
{
  g_return_if_fail (BIBLE_IS_VERSE (self));
  g_object_set (self, "version_id", version_id, NULL);
}

GPtrArray*
bible_verse_search_by_refs (Refs *refs, guint version, GOrmContext *ctx)
{
  g_return_val_if_fail (refs!=NULL, NULL);
  return bible_verse_search__in (version, bible_refs_get_bNumber (refs), bible_refs_get_cNumber (refs), ctx);
}

GPtrArray*
bible_verse_search__in (guint version, guint bNumber, guint cNumber, GOrmContext *ctx){
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GPtrArray *res;

  GValue version_value = G_VALUE_INIT;
  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;

  GError *error = NULL;

  g_value_init(&version_value, G_TYPE_INT);
  if (version == 0){
    version = tools_locale_get_version_default_or_ramdom();
  }
  g_value_set_int (&version_value, version);
  query = g_orm_query_filter (query, "version_id","=", &version_value, NULL);

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_value_init(&cNumber_value, G_TYPE_INT);
  g_value_set_int(&cNumber_value, cNumber);
  query = g_orm_query_filter (query, "cNumber","=", &cNumber_value, NULL);


  res = g_orm_models_filter (BIBLE_TYPE_VERSE, query, &error, ctx);


  g_value_unset(&version_value);
  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);

  if (error){
    g_warning ("ERROR FILTER: %s", error->message);
    return NULL;
  }

  return res;
}

void
bible_verse_set_book (Verse *verse, Book *book)
{

  g_return_if_fail (verse!=NULL);

  if (verse->book){
    g_object_unref (verse->book);
  }

  if (book)
    verse->book = g_object_ref(book);
  else
    verse->book = NULL;
}

Book*
bible_verse_get_book (Verse *verse, GOrmContext *context, GError **error){
  g_autoptr(GOrmQuery) query = g_orm_query_new ();

  GValue locale_value = G_VALUE_INIT;
  GValue bNumber_value  = G_VALUE_INIT;

  g_autoptr(GPtrArray) books = NULL;

  g_return_val_if_fail (verse!=NULL, NULL);

  if (verse->book){
    return verse->book;
  }

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, bible_verse_get_locale (verse) );
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);


  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int (&bNumber_value, bible_verse_get_bNumber (verse));
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_orm_query_set_limit (query, 1);

  books = g_orm_models_filter (BIBLE_TYPE_BOOK, query, error, context);

  g_value_unset(&locale_value);
  g_value_unset(&bNumber_value);

  if (books == NULL || books->len < 1){
    verse->book = NULL;
    return NULL;
  }

  bible_verse_set_book (verse, BIBLE_BOOK(g_ptr_array_index (books, 0)));

  return g_object_ref(verse->book);
}
