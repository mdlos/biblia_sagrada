/* bibleAuthorNote.c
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

#include <glib.h>
#include <gorm/models.h>
#include <gorm/meta.h>

#include "bibleAuthorNote.h"

struct _AuthorNote {
  GOrmModels parent_instance;

  gchar *uid;
  gchar *full_name;/* Author Full Name */
  gchar *public_name;/* Author Public Name */
  gchar *date_birth;/* Author Date of Birth */
  gchar *email;/* Author E-mail */
};

G_DEFINE_FINAL_TYPE (AuthorNote, bible_author_note, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_UID,
  PROP_FULL_NAME,
  PROP_PUBLIC_NAME,
  PROP_DATE_BIRTH,
  PROP_EMAIL,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

/* GObject: Set Property (usado internamente por g_object_set) */
static void
bible_author_note_set_property (GObject      *object,
                                guint         property_id,
                                const GValue *value,
                                GParamSpec   *pspec)
{
  AuthorNote *self = BIBLE_AUTHOR_NOTE (object);

  switch (property_id)
    {
    case PROP_UID:
      bible_author_note_set_uid (self, g_value_get_string (value));
      break;
    case PROP_FULL_NAME:
      bible_author_note_set_full_name (self, g_value_get_string (value));
      break;
    case PROP_PUBLIC_NAME:
      bible_author_note_set_public_name (self, g_value_get_string (value));
      break;
    case PROP_DATE_BIRTH:
      bible_author_note_set_date_birth (self, g_value_get_string (value));
      break;
    case PROP_EMAIL:
      bible_author_note_set_email (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* GObject: Get Property (usado internamente por g_object_get) */
static void
bible_author_note_get_property (GObject    *object,
                                guint       property_id,
                                GValue     *value,
                                GParamSpec *pspec)
{
  AuthorNote *self = BIBLE_AUTHOR_NOTE (object);

  switch (property_id)
    {
    case PROP_UID:
      g_value_set_string (value, self->uid);
      break;
    case PROP_FULL_NAME:
      g_value_set_string (value, self->full_name);
      break;
    case PROP_PUBLIC_NAME:
      g_value_set_string (value, self->public_name);
      break;
    case PROP_DATE_BIRTH:
      g_value_set_string (value, self->date_birth);
      break;
    case PROP_EMAIL:
      g_value_set_string (value, self->email);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* Ciclo de Vida: Finalize */
static void
bible_author_note_finalize (GObject *object)
{
  AuthorNote *self = BIBLE_AUTHOR_NOTE (object);

  g_clear_pointer (&self->uid, g_free);
  g_clear_pointer (&self->full_name, g_free);
  g_clear_pointer (&self->public_name, g_free);
  g_clear_pointer (&self->date_birth, g_free);

  G_OBJECT_CLASS (bible_author_note_parent_class)->finalize (object);
}

/* Inicialização da Classe */
static void
bible_author_note_class_init (AuthorNoteClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->set_property = bible_author_note_set_property;
  object_class->get_property = bible_author_note_get_property;
  object_class->finalize = bible_author_note_finalize;

  /* Instalação das Propriedades GObject */
  properties[PROP_UID] =
    g_param_spec_string ("uid", "UID", "Author unique identifier",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_FULL_NAME] =
    g_param_spec_string ("full_name", "Full Name", "Author full name",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_NICK | G_PARAM_STATIC_BLURB);

  properties[PROP_PUBLIC_NAME] =
    g_param_spec_string ("public_name", "Public Name", "Author public name",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_NICK | G_PARAM_STATIC_BLURB);

  properties[PROP_DATE_BIRTH] =
    g_param_spec_string ("date_birth", "Date of Birth", "Author date of birth",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_NICK | G_PARAM_STATIC_BLURB);

  properties[PROP_EMAIL] =
    g_param_spec_string ("email", "E-mail", "Author e-mail",
                         NULL, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  /* LibGORM */
  g_orm_models_class_set_primary_key (models_class, "uid");
  g_orm_models_class_set_table_name (models_class, "bibleAuthorNote");

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

/* Inicialização da Instância */
static void
bible_author_note_init (AuthorNote *self)
{
  self->uid = NULL;
  self->full_name = NULL;
  self->public_name = NULL;
  self->date_birth = NULL;
  self->email = NULL;
}

/* Construtor Público */
AuthorNote *
bible_author_note_new (void)
{
  return g_object_new (BIBLE_TYPE_AUTHOR_NOTE, NULL);
}

AuthorNote *
bible_author_note_new_by_uid (const gchar *v_code, GOrmContext *context, GError **error)
{
  AuthorNote *author = NULL;
  GPtrArray *existing_authors;
  g_autoptr(GOrmQuery) a_query = g_orm_query_new ();
  GValue a_uid_val = G_VALUE_INIT;

  // Exemplo assumindo pesquisa por campo chave do arquivo ou código da versão
  g_value_init (&a_uid_val, G_TYPE_STRING);
  g_value_set_string (&a_uid_val, v_code);
  a_query = g_orm_query_filter (a_query, "uid", "=", &a_uid_val, NULL);
  g_orm_query_set_limit (a_query, 1);

  existing_authors = g_orm_models_filter (BIBLE_TYPE_AUTHOR_NOTE, a_query, error, context);
  g_value_unset (&a_uid_val);

  if (existing_authors && existing_authors->len > 0) {
    author = g_object_ref (BIBLE_AUTHOR_NOTE (g_ptr_array_index (existing_authors, 0)));
    g_ptr_array_unref (existing_authors);
  }
  return author;
}

/* --- GETTERS --- */

const gchar *
bible_author_note_get_uid (AuthorNote *self)
{
  g_return_val_if_fail (BIBLE_IS_AUTHOR_NOTE (self), NULL);
  return self->uid;
}

const gchar *
bible_author_note_get_full_name (AuthorNote *self)
{
  g_return_val_if_fail (BIBLE_IS_AUTHOR_NOTE (self), NULL);
  return self->full_name;
}

const gchar *
bible_author_note_get_public_name (AuthorNote *self)
{
  g_return_val_if_fail (BIBLE_IS_AUTHOR_NOTE (self), NULL);
  return self->public_name;
}

const gchar *
bible_author_note_get_date_birth (AuthorNote *self)
{
  g_return_val_if_fail (BIBLE_IS_AUTHOR_NOTE (self), NULL);
  return self->date_birth;
}

const gchar *
bible_author_note_get_email (AuthorNote *self)
{
  g_return_val_if_fail (BIBLE_IS_AUTHOR_NOTE (self), NULL);
  return self->email;
}

/* --- SETTERS --- */

void
bible_author_note_set_uid (AuthorNote *self, const gchar *uid)
{
  g_return_if_fail (BIBLE_IS_AUTHOR_NOTE (self));

  if (g_strcmp0 (self->uid, uid) != 0)
    {
      g_free (self->uid);
      self->uid = g_strdup (uid);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_UID]);
    }
}

void
bible_author_note_set_full_name (AuthorNote *self, const gchar *full_name)
{
  g_return_if_fail (BIBLE_IS_AUTHOR_NOTE (self));

  if (g_strcmp0 (self->full_name, full_name) != 0)
    {
      g_free (self->full_name);
      self->full_name = g_strdup (full_name);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FULL_NAME]);
    }
}

void
bible_author_note_set_public_name (AuthorNote *self, const gchar *public_name)
{
  g_return_if_fail (BIBLE_IS_AUTHOR_NOTE (self));

  if (g_strcmp0 (self->public_name, public_name) != 0)
    {
      g_free (self->public_name);
      self->public_name = g_strdup (public_name);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PUBLIC_NAME]);
    }
}

void
bible_author_note_set_date_birth (AuthorNote *self, const gchar *date_birth)
{
  g_return_if_fail (BIBLE_IS_AUTHOR_NOTE (self));

  if (g_strcmp0 (self->date_birth, date_birth) != 0)
    {
      g_free (self->date_birth);
      self->date_birth = g_strdup (date_birth);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_DATE_BIRTH]);
    }
}

void
bible_author_note_set_email (AuthorNote *self, const gchar *email)
{
  g_return_if_fail (BIBLE_IS_AUTHOR_NOTE (self));

  if (g_strcmp0 (self->email, email) != 0)
    {
      g_free (self->email);
      self->email = g_strdup (email);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_EMAIL]);
    }
}
