/* bibleRefs.c
 *
 * Copyright 2026 https://gitlab.com
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include <glib.h>
#include <gorm/models.h>
#include <gorm/query.h>

#include "bibleRefs.h"
#include "bibleBook.h"

struct _Refs {
  GOrmModels parent_instance;

  guint id;
  guint bNumber; /* Book Number */
  guint cNumber; /* Chapter Number */
  guint vCount;  /* Verse Count */
};

enum {
  PROP_0,
  PROP_ID,
  PROP_BNUMBER,
  PROP_CNUMBER,
  PROP_VCOUNT,
  N_PROPERTIES
};

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

G_DEFINE_FINAL_TYPE (Refs, bible_refs, G_ORM_TYPE_MODELS)

/* 1. Inicializador da Instância */
static void
bible_refs_init (Refs *self)
{
  self->id = 0;
  self->bNumber = 0;
  self->cNumber = 0;
  self->vCount = 0;

  g_orm_models_set_pk (G_ORM_MODELS(self), "id");
  g_orm_models_set_table_name (G_ORM_MODELS(self), "bibleCi");
}

/* 2. Setters de Propriedade */
static void
bible_refs_set_property (GObject      *object,
                         guint         property_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  Refs *self = BIBLE_REFS (object);

  switch (property_id)
    {
    case PROP_ID:
      self->id = g_value_get_uint (value);
      break;
    case PROP_BNUMBER:
      self->bNumber = g_value_get_uint (value);
      break;
    case PROP_CNUMBER:
      self->cNumber = g_value_get_uint (value);
      break;
    case PROP_VCOUNT:
      self->vCount = g_value_get_uint (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* 3. Getters de Propriedade */
static void
bible_refs_get_property (GObject    *object,
                         guint       property_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  Refs *self = BIBLE_REFS (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_BNUMBER:
      g_value_set_uint (value, self->bNumber);
      break;
    case PROP_CNUMBER:
      g_value_set_uint (value, self->cNumber);
      break;
    case PROP_VCOUNT:
      g_value_set_uint (value, self->vCount);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
bible_refs_class_init (RefsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *glass = G_ORM_MODELS_CLASS (klass);

  glass->_meta = g_orm_meta_new ();
  g_orm_meta_set_table_name (glass->_meta, "bibleCi");

  object_class->set_property = bible_refs_set_property;
  object_class->get_property = bible_refs_get_property;

  // Como não há strings alocadas dinamicamente, omitimos o método finalize.

  obj_properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "ID de Referência",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_BNUMBER] =
    g_param_spec_uint ("bNumber", "Book Number", "Número do Livro",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_CNUMBER] =
    g_param_spec_uint ("cNumber", "Chapter Number", "Número do Capítulo",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  obj_properties[PROP_VCOUNT] =
    g_param_spec_uint ("vCount", "Verse Count", "Total de Versículos",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);
}

Refs *
bible_refs_new (void)
{
  return g_object_new (BIBLE_TYPE_REFS, NULL);
}

Refs *
bible_refs_new_with_data (guint bNumber, guint cNumber, GOrmContext *context, GError **error)
{
  GOrmQuery *query = g_orm_query_new ();
  GPtrArray *res;

  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;

  g_orm_query_set_limit (query, 1);

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_value_init(&cNumber_value, G_TYPE_INT);
  g_value_set_int(&cNumber_value, cNumber);
  query = g_orm_query_filter (query, "cNumber","=", &cNumber_value, NULL);

  res = g_orm_models_filter (BIBLE_TYPE_REFS, query, error, context);

  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);

  if (error && *error){
    return NULL;
  }

  if (res->len < 1){
    return NULL;
  }

  return BIBLE_REFS (g_ptr_array_index (res, 0));
}

guint
bible_refs_get_id (Refs *self)
{
  g_return_val_if_fail (BIBLE_IS_REFS (self), 0);
  return self->id;
}

void
bible_refs_set_id (Refs *self, guint id)
{
  g_return_if_fail (BIBLE_IS_REFS (self));
  g_object_set (self, "id", id, NULL);
}

guint
bible_refs_get_bNumber (Refs *self)
{
  g_return_val_if_fail (BIBLE_IS_REFS (self), 0);
  return self->bNumber;
}

void
bible_refs_set_bNumber (Refs *self, guint b_number)
{
  g_return_if_fail (BIBLE_IS_REFS (self));
  g_object_set (self, "bNumber", b_number, NULL);
}

guint
bible_refs_get_cNumber (Refs *self)
{
  g_return_val_if_fail (BIBLE_IS_REFS (self), 0);
  return self->cNumber;
}

void
bible_refs_set_cNumber (Refs *self, guint c_number)
{
  g_return_if_fail (BIBLE_IS_REFS (self));
  g_object_set (self, "cNumber", c_number, NULL);
}

guint
bible_refs_get_vCount (Refs *self)
{
  g_return_val_if_fail (BIBLE_IS_REFS (self), 0);
  return self->vCount;
}

void
bible_refs_set_vCount (Refs *self, guint v_count)
{
  g_return_if_fail (BIBLE_IS_REFS (self));
  g_object_set (self, "vCount", v_count, NULL);
}

Book*
bible_refs_get_book (Refs *refs, gchar *locale, GOrmContext *context, GError **error){
  GOrmQuery *query = g_orm_query_new ();

  GValue locale_value = G_VALUE_INIT;
  GValue bNumber_value  = G_VALUE_INIT;

  GPtrArray *books;

  g_return_val_if_fail (refs!=NULL, NULL);

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, locale );
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);


  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int (&bNumber_value, bible_refs_get_bNumber (refs));
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_orm_query_set_limit (query, 1);

  books = g_orm_models_filter (BIBLE_TYPE_BOOK, query, error, context);

  g_value_unset(&locale_value);
  g_value_unset(&bNumber_value);

  if (books->len < 1){
    return NULL;
  }

  return BIBLE_BOOK(g_ptr_array_index (books, 0));
}
