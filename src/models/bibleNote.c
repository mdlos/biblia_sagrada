/* bibleNote.c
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

#include "config.h"

#include "bibleNote.h"

#include <libgorm.h>

enum {
  PROP_0,
  PROP_ID,
  PROP_BNUMBER,
  PROP_CNUMBER,
  PROP_VNUMBER,
  PROP_CHANGEDT,
  PROP_MARK,
  PROP_NOTE,
  PROP_LOCALE,
  PROP_AUTHOR_UID,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

struct _Note {
  GOrmModels parent_instance;

  guint id;
  guint bNumber; /* Book Number */
  guint cNumber; /* Chapter Number */
  guint vNumber; /* Verse Number */
  gchar *changeDt; /* Date change Note */
  guint mark; /* Bookmark code */
  gchar *note; /* Text note */
  gchar *locale;
  gchar *author_uid; /* Author Note */
};

/* Definição do Tipo */
G_DEFINE_FINAL_TYPE (Note, bible_note, G_ORM_TYPE_MODELS)

/* Inicialização da Instância */
static void
bible_note_init (Note *self)
{
  self->id = 0;
  self->bNumber = 0;
  self->cNumber = 0;
  self->vNumber = 0;
  self->changeDt = NULL;
  self->mark = 0;
  self->note = NULL;
  self->locale = NULL;
  self->author_uid = NULL;
}

/* Finalização / Liberação de Memória */
static void
bible_note_finalize (GObject *object)
{
  Note *self = BIBLE_NOTE (object);

  g_free (self->changeDt);
  g_free (self->note);
  g_free (self->locale);
  g_free (self->author_uid);

  G_OBJECT_CLASS (bible_note_parent_class)->finalize (object);
}

/* Setter Interno do GObject */
static void
bible_note_set_property (GObject      *object,
                         guint         property_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  Note *self = BIBLE_NOTE (object);

  switch (property_id)
    {
    case PROP_ID:
      bible_note_set_id (self, g_value_get_uint (value));
      break;
    case PROP_BNUMBER:
      bible_note_set_bNumber (self, g_value_get_uint (value));
      break;
    case PROP_CNUMBER:
      bible_note_set_cNumber (self, g_value_get_uint (value));
      break;
    case PROP_VNUMBER:
      bible_note_set_vNumber (self, g_value_get_uint (value));
      break;
    case PROP_CHANGEDT:
      bible_note_set_changeDt (self, g_value_get_string (value));
      break;
    case PROP_MARK:
      bible_note_set_mark (self, g_value_get_uint (value));
      break;
    case PROP_NOTE:
      bible_note_set_note (self, g_value_get_string (value));
      break;
    case PROP_LOCALE:
      g_free (self->locale);
      self->locale = g_value_dup_string (value);
      break;
    case PROP_AUTHOR_UID:
      bible_note_set_author_uid (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* Getter Interno do GObject */
static void
bible_note_get_property (GObject    *object,
                         guint       property_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  Note *self = BIBLE_NOTE (object);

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
    case PROP_VNUMBER:
      g_value_set_uint (value, self->vNumber);
      break;
    case PROP_CHANGEDT:
      g_value_set_string (value, self->changeDt);
      break;
    case PROP_MARK:
      g_value_set_uint (value, self->mark);
      break;
    case PROP_NOTE:
      g_value_set_string (value, self->note);
      break;
    case PROP_LOCALE:
      g_value_set_string (value, self->locale);
      break;
    case PROP_AUTHOR_UID:
      g_value_set_string (value, self->author_uid);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* Inicialização da Classe GObject */
static void
bible_note_class_init (NoteClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *orm_class = G_ORM_MODELS_CLASS (klass);

  gobject_class->finalize = bible_note_finalize;
  gobject_class->set_property = bible_note_set_property;
  gobject_class->get_property = bible_note_get_property;

  g_orm_models_class_set_table_name (orm_class, "bibleNote");

  /* Instalação das Propriedades */
  properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Note ID",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_BNUMBER] =
    g_param_spec_uint ("bNumber", "Book Number", "Book Number",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CNUMBER] =
    g_param_spec_uint ("cNumber", "Chapter Number", "Chapter Number",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_VNUMBER] =
    g_param_spec_uint ("vNumber", "Verse Number", "Verse Number",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CHANGEDT] =
    g_param_spec_string ("changeDt", "Change Date", "Date change note",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_MARK] =
    g_param_spec_uint ("mark", "Mark", "Bookmark code",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_NOTE] =
    g_param_spec_string ("note", "Note", "Text note",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Idioma",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_AUTHOR_UID] =
    g_param_spec_string ("author_uid", "Author UID", "Author Note",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_NICK | G_PARAM_STATIC_BLURB);

  g_object_class_install_properties (gobject_class, N_PROPERTIES, properties);
}

/* Construtor */
Note *
bible_note_new (void)
{
  return g_object_new (BIBLE_TYPE_NOTE, NULL);
}

Note *
bible_note_new_with_data (guint bNumber, guint cNumber, guint vNumber)
{
  return g_object_new (BIBLE_TYPE_NOTE,
                       "bNumber", bNumber,
                       "cNumber", cNumber,
                       "vNumber", vNumber,
                       NULL);
}

/* --- GETTERS E SETTERS PÚBLICOS --- */

guint
bible_note_get_id (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), 0);
  return self->id;
}

void
bible_note_set_id (Note *self, guint id)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (self->id != id)
    {
      self->id = id;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
    }
}

guint
bible_note_get_bNumber (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), 0);
  return self->bNumber;
}

void
bible_note_set_bNumber (Note *self, guint bNumber)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (self->bNumber != bNumber)
    {
      self->bNumber = bNumber;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_BNUMBER]);
    }
}

guint
bible_note_get_cNumber (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), 0);
  return self->cNumber;
}

void
bible_note_set_cNumber (Note *self, guint cNumber)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (self->cNumber != cNumber)
    {
      self->cNumber = cNumber;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CNUMBER]);
    }
}

guint
bible_note_get_vNumber (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), 0);
  return self->vNumber;
}

void
bible_note_set_vNumber (Note *self, guint vNumber)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (self->vNumber != vNumber)
    {
      self->vNumber = vNumber;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VNUMBER]);
    }
}

const gchar *
bible_note_get_changeDt (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), NULL);
  return self->changeDt;
}

void
bible_note_set_changeDt (Note *self, const gchar *changeDt)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (g_strcmp0 (self->changeDt, changeDt) != 0)
    {
      g_free (self->changeDt);
      self->changeDt = g_strdup (changeDt);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CHANGEDT]);
    }
}

guint
bible_note_get_mark (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), 0);
  return self->mark;
}

void
bible_note_set_mark (Note *self, guint mark)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (self->mark != mark)
    {
      self->mark = mark;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MARK]);
    }
}

const gchar *
bible_note_get_note (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), NULL);
  return self->note;
}

void
bible_note_set_note (Note *self, const gchar *note)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (g_strcmp0 (self->note, note) != 0)
    {
      g_free (self->note);
      self->note = g_strdup (note);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_NOTE]);
    }
}

const gchar *
bible_note_get_locale (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), NULL);
  return self->locale; // Retorna "const" para proteger a string interna
}

void
bible_note_set_locale (Note *self, const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  g_object_set (self, "locale", locale, NULL);
}

const gchar *
bible_note_get_author_uid (Note *self)
{
  g_return_val_if_fail (BIBLE_IS_NOTE (self), NULL);
  return self->author_uid;
}

void
bible_note_set_author_uid (Note *self, const gchar *author_uid)
{
  g_return_if_fail (BIBLE_IS_NOTE (self));
  if (g_strcmp0 (self->author_uid, author_uid) != 0)
    {
      g_free (self->author_uid);
      self->author_uid = g_strdup (author_uid);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_AUTHOR_UID]);
    }
}

GPtrArray*
bible_note_search__in (gchar *locale, guint bNumber, guint cNumber, guint vNumber, GOrmContext *ctx)
{
  g_autoptr(GOrmQuery) query = g_orm_query_new ();
  GPtrArray *res;

  GValue locale_value  = G_VALUE_INIT;
  GValue bNumber_value = G_VALUE_INIT;
  GValue cNumber_value = G_VALUE_INIT;
  GValue vNumber_value = G_VALUE_INIT;

  GError *error = NULL;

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

  res = g_orm_models_filter (BIBLE_TYPE_NOTE, query, &error, ctx);

  g_value_unset(&locale_value);
  g_value_unset(&bNumber_value);
  g_value_unset(&cNumber_value);
  g_value_unset(&vNumber_value);

  if (error){
    g_warning ("ERROR FILTER: %s", error->message);
    return NULL;
  }

  return res;
}
