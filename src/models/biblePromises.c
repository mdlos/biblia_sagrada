/* biblePromises.c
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

#include "biblePromises.h"
#include "bibleVerse.h"
#include "bibleBook.h"
#include "bibleTag.h"

#include "../tools/tools_locale.h"

struct _Promises {
    GOrmModels parent_instance;

    guint id;
    guint bNumber;     /* Book Number */
    guint cNumber;     /* Chapter Number */
    guint tovNumber;   /* Verse to Number */
    guint fromvNumber; /* Verse from Number */
};

G_DEFINE_FINAL_TYPE (Promises, bible_promises, G_ORM_TYPE_MODELS)

enum {
    PROP_0,
    PROP_ID,
    PROP_BNUMBER,
    PROP_CNUMBER,
    PROP_TOVNUMBER,
    PROP_FROMVNUMBER,
    N_PROPERTIES
};

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

static void
bible_promises_set_property (GObject      *object,
                             guint         property_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
    Promises *self = BIBLE_PROMISES (object);

    switch (property_id) {
    case PROP_ID:
        bible_promises_set_id (self, g_value_get_uint (value));
        break;
    case PROP_BNUMBER:
        bible_promises_set_bNumber (self, g_value_get_uint (value));
        break;
    case PROP_CNUMBER:
        bible_promises_set_cNumber (self, g_value_get_uint (value));
        break;
    case PROP_TOVNUMBER:
        bible_promises_set_tovNumber (self, g_value_get_uint (value));
        break;
    case PROP_FROMVNUMBER:
        bible_promises_set_fromvNumber (self, g_value_get_uint (value));
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
        break;
    }
}

static void
bible_promises_get_property (GObject    *object,
                             guint       property_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
    Promises *self = BIBLE_PROMISES (object);

    switch (property_id) {
    case PROP_ID:
        g_value_set_uint (value, bible_promises_get_id (self));
        break;
    case PROP_BNUMBER:
        g_value_set_uint (value, bible_promises_get_bNumber (self));
        break;
    case PROP_CNUMBER:
        g_value_set_uint (value, bible_promises_get_cNumber (self));
        break;
    case PROP_TOVNUMBER:
        g_value_set_uint (value, bible_promises_get_tovNumber (self));
        break;
    case PROP_FROMVNUMBER:
        g_value_set_uint (value, bible_promises_get_fromvNumber (self));
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
        break;
    }
}

static void
bible_promises_class_init (PromisesClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *glass = G_ORM_MODELS_CLASS (klass);

  glass->_meta = g_orm_meta_new ();
  g_orm_meta_set_table_name (glass->_meta, "biblePromises");

    object_class->set_property = bible_promises_set_property;
    object_class->get_property = bible_promises_get_property;

    obj_properties[PROP_ID] =
        g_param_spec_uint ("id",
                           "ID",
                           "Unique Identifier",
                           0, G_MAXUINT, 0,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    obj_properties[PROP_BNUMBER] =
        g_param_spec_uint ("bNumber",
                           "Book Number",
                           "Number of the book",
                           0, G_MAXUINT, 0,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    obj_properties[PROP_CNUMBER] =
        g_param_spec_uint ("cNumber",
                           "Chapter Number",
                           "Number of the chapter",
                           0, G_MAXUINT, 0,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    obj_properties[PROP_TOVNUMBER] =
        g_param_spec_uint ("tovNumber",
                           "Verse To Number",
                           "End verse number",
                           0, G_MAXUINT, 0,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    obj_properties[PROP_FROMVNUMBER] =
        g_param_spec_uint ("fromvNumber",
                           "Verse From Number",
                           "Start verse number",
                           0, G_MAXUINT, 0,
                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

    g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);
}

static void
bible_promises_init (Promises *self)
{
  self->id = 0;
  self->bNumber = 0;
  self->cNumber = 0;
  self->tovNumber = 0;
  self->fromvNumber = 0;

  g_orm_models_set_pk (G_ORM_MODELS(self), "id");
  g_orm_models_set_table_name (G_ORM_MODELS(self), "biblePromises");
}

Promises *
bible_promises_new (void)
{
    return g_object_new (BIBLE_TYPE_PROMISES, NULL);
}

Promises*
bible_promises_new_ramdom (GOrmContext *context, GError **error){
  GOrmQuery *query = g_orm_query_new ();
  GPtrArray *promises;
  g_orm_query_set_limit (query, 1);
  g_orm_query_set_order_by (query, "RANDOM()");

  promises = g_orm_models_filter (BIBLE_TYPE_PROMISES, query, error, context);

  if (promises->len < 1){
    return NULL;
  }

  return BIBLE_PROMISES (g_ptr_array_index (promises, 0));
}

/* Getters & Setters */

guint
bible_promises_get_id (Promises *self)
{
    g_return_val_if_fail (BIBLE_IS_PROMISES (self), 0);
    return self->id;
}

void
bible_promises_set_id (Promises *self, guint id)
{
    g_return_if_fail (BIBLE_IS_PROMISES (self));

    if (self->id != id) {
        self->id = id;
        g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_ID]);
    }
}

guint
bible_promises_get_bNumber (Promises *self)
{
    g_return_val_if_fail (BIBLE_IS_PROMISES (self), 0);
    return self->bNumber;
}

void
bible_promises_set_bNumber (Promises *self, guint bNumber)
{
    g_return_if_fail (BIBLE_IS_PROMISES (self));

    if (self->bNumber != bNumber) {
        self->bNumber = bNumber;
        g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_BNUMBER]);
    }
}

guint
bible_promises_get_cNumber (Promises *self)
{
    g_return_val_if_fail (BIBLE_IS_PROMISES (self), 0);
    return self->cNumber;
}

void
bible_promises_set_cNumber (Promises *self, guint cNumber)
{
    g_return_if_fail (BIBLE_IS_PROMISES (self));

    if (self->cNumber != cNumber) {
        self->cNumber = cNumber;
        g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_CNUMBER]);
    }
}

guint
bible_promises_get_tovNumber (Promises *self)
{
    g_return_val_if_fail (BIBLE_IS_PROMISES (self), 0);
    return self->tovNumber;
}

void
bible_promises_set_tovNumber (Promises *self, guint tovNumber)
{
    g_return_if_fail (BIBLE_IS_PROMISES (self));

    if (self->tovNumber != tovNumber) {
        self->tovNumber = tovNumber;
        g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_TOVNUMBER]);
    }
}

guint
bible_promises_get_fromvNumber (Promises *self)
{
    g_return_val_if_fail (BIBLE_IS_PROMISES (self), 0);
    return self->fromvNumber;
}

void
bible_promises_set_fromvNumber (Promises *self, guint fromvNumber)
{
    g_return_if_fail (BIBLE_IS_PROMISES (self));

    if (self->fromvNumber != fromvNumber) {
        self->fromvNumber = fromvNumber;
        g_object_notify_by_pspec (G_OBJECT (self), obj_properties[PROP_FROMVNUMBER]);
    }
}

gchar*
bible_promises_get_vText (Promises *self, GOrmContext *context, GError **error){
  g_autoptr(GOrmQuery) query = g_orm_query_new ();
  GPtrArray *res;
  gchar* res_string = NULL;

  guint version_id;

  GValue locale_value = G_VALUE_INIT;
  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;
  GValue vNumber_value = G_VALUE_INIT;

  g_return_val_if_fail (BIBLE_IS_PROMISES (self), NULL);

  version_id = tools_locale_get_version_default_or_ramdom ();

  if (version_id==0){
    g_autofree gchar *locale = tools_locale_get_default ();
    g_value_init(&locale_value, G_TYPE_STRING);
    g_value_set_string(&locale_value, locale);
    query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);
  } else {
    g_value_init(&locale_value, G_TYPE_INT);
    g_value_set_int(&locale_value, version_id);
    query = g_orm_query_filter (query, "version_id","=", &locale_value, NULL);
  }

  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int(&bNumber_value, self->bNumber);
  query = g_orm_query_filter (query, "bNumber","=", &bNumber_value, NULL);

  g_value_init(&cNumber_value, G_TYPE_INT);
  g_value_set_int(&cNumber_value, self->cNumber);
  query = g_orm_query_filter (query, "cNumber","=", &cNumber_value, NULL);

  if (self->fromvNumber){
    g_orm_query_set_between (query, g_strdup_printf ("AND vNumber BETWEEN %d AND %d", self->tovNumber, self->fromvNumber) );
  }else{
    g_value_init(&vNumber_value, G_TYPE_INT);
    g_value_set_int(&vNumber_value, self->tovNumber);
    query = g_orm_query_filter (query, "vNumber","=", &vNumber_value, NULL);
  }

  res = g_orm_models_filter (BIBLE_TYPE_VERSE, query, error, context);

  if (error && *error){
    g_warning ("promises_get_vText: %s", ((GError*)*error)->message);
    return g_strdup ("");
  }

  for (guint i=0;i < res->len;i++){
    Verse *verse = g_ptr_array_index (res, i);
    if (res_string!=NULL)
      res_string = g_strconcat (res_string, " ", bible_verse_get_vText (verse), NULL);
    else
      res_string = g_strdup (bible_verse_get_vText (verse));
    g_object_unref (verse);
  }

  g_value_unset(&locale_value);
  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);
  if (self->fromvNumber){
    g_value_unset(&vNumber_value);
  }
  return res_string;
}

Book*
bible_promises_get_book (Promises *promises,
                         const gchar *locale,
                         GOrmContext *context, GError **error)
{
  GOrmQuery *query = g_orm_query_new ();

  GValue locale_value = G_VALUE_INIT;
  GValue bNumber_value  = G_VALUE_INIT;

  GPtrArray *books;

  g_return_val_if_fail (promises!=NULL, NULL);

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, locale );
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);


  g_value_init(&bNumber_value, G_TYPE_INT);
  g_value_set_int (&bNumber_value, bible_promises_get_bNumber (promises));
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

GPtrArray*
bible_promises_get_tags (Promises *self, const gchar *locale, GOrmContext *context, GError **error)
{
  g_autoptr(GOrmQuery) query    = g_orm_query_new ();
  g_autoptr(GOrmQuery) subquery = g_orm_query_new_with_base ("SELECT tag_id FROM m2m_promises_tags WHERE");
  GPtrArray *res = NULL;

  GValue locale_value = G_VALUE_INIT;
  GValue promise_id_value = G_VALUE_INIT;

  guint promise_id;
  g_autofree gchar *subquery_str = NULL;

  /* 1. Filtro normal de Locale (tabela bibleTag) */
  g_value_init (&locale_value, G_TYPE_STRING);
  g_value_set_string (&locale_value, locale);
  query = g_orm_query_filter (query, "locale", "=", &locale_value, NULL);

  /* 2. Prepara o valor do ID para a Subquery */
  promise_id = bible_promises_get_id (self);
  g_value_init (&promise_id_value, G_TYPE_INT);
  g_value_set_int (&promise_id_value, (gint)promise_id);

  subquery = g_orm_query_filter (subquery, "promise_id", "=", &promise_id_value, NULL);

  /* 3. Aplica a Subquery utilizando a nova função do seu ORM */
  query = g_orm_query_subquery (query, "id", "IN", subquery);

  /* 4. Executa o filtro buscando objetos do tipo Tag */
  res = g_orm_models_filter (BIBLE_TYPE_TAG, query, error, context);

  /* Limpeza de memória */
  g_value_unset (&locale_value);
  g_value_unset (&promise_id_value);

  if (error && *error) {
      g_warning ("ERROR FILTER TAGS: %s", (*error)->message);
      return NULL;
  }

  return res;
}
