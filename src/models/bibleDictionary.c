/* bibleDictionary.c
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

#include "bibleDictionary.h"

#include <libgorm.h>

struct _Dictionary {
  GOrmModels parent_instance;

  guint id;
  gchar *locale;
  gchar *term;
  gchar *definition;
};

G_DEFINE_FINAL_TYPE (Dictionary, bible_dictionary, G_ORM_TYPE_MODELS)

/*
 * preciso criar um dicionario com varias referencias cruzadas, para ser autentico...
 * entre eles: (Termo e definição)
 * m2m - versiculos, personagem, lugares, fotos;
*/

enum {
  PROP_0,
  PROP_ID,
  PROP_LOCALE,
  PROP_TERM,
  PROP_DEFINITION,
  N_PROPS
};

static GParamSpec *properties[N_PROPS] = { NULL, };

/* Getters e Setters públicos */

guint
bible_dictionary_get_id (Dictionary *self)
{
  g_return_val_if_fail (BIBLE_IS_DICTIONARY (self), 0);
  return self->id;
}

void
bible_dictionary_set_id (Dictionary *self,
                         guint       id)
{
  g_return_if_fail (BIBLE_IS_DICTIONARY (self));

  if (self->id == id)
    return;

  self->id = id;
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
}

const gchar *
bible_dictionary_get_locale (Dictionary *self)
{
  g_return_val_if_fail (BIBLE_IS_DICTIONARY (self), NULL);
  return self->locale;
}

void
bible_dictionary_set_locale (Dictionary  *self,
                             const gchar *locale)
{
  g_return_if_fail (BIBLE_IS_DICTIONARY (self));

  if (g_strcmp0 (self->locale, locale) == 0)
    return;

  g_clear_pointer (&self->locale, g_free);
  self->locale = g_strdup (locale);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOCALE]);
}

const gchar *
bible_dictionary_get_term (Dictionary *self)
{
  g_return_val_if_fail (BIBLE_IS_DICTIONARY (self), NULL);
  return self->term;
}

void
bible_dictionary_set_term (Dictionary  *self,
                           const gchar *term)
{
  g_return_if_fail (BIBLE_IS_DICTIONARY (self));

  if (g_strcmp0 (self->term, term) == 0)
    return;

  g_clear_pointer (&self->term, g_free);
  self->term = g_strdup (term);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TERM]);
}

const gchar *
bible_dictionary_get_definition (Dictionary *self)
{
  g_return_val_if_fail (BIBLE_IS_DICTIONARY (self), NULL);
  return self->definition;
}

void
bible_dictionary_set_definition (Dictionary  *self,
                                 const gchar *definition)
{
  g_return_if_fail (BIBLE_IS_DICTIONARY (self));

  if (g_strcmp0 (self->definition, definition) == 0)
    return;

  g_clear_pointer (&self->definition, g_free);
  self->definition = g_strdup (definition);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_DEFINITION]);
}

/* Métodos internos do GObject */

static void
bible_dictionary_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  Dictionary *self = BIBLE_DICTIONARY (object);

  switch (prop_id)
    {
    case PROP_ID:
      g_value_set_uint (value, bible_dictionary_get_id (self));
      break;
    case PROP_LOCALE:
      g_value_set_string (value, bible_dictionary_get_locale (self));
      break;
    case PROP_TERM:
      g_value_set_string (value, bible_dictionary_get_term (self));
      break;
    case PROP_DEFINITION:
      g_value_set_string (value, bible_dictionary_get_definition (self));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_dictionary_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  Dictionary *self = BIBLE_DICTIONARY (object);

  switch (prop_id)
    {
    case PROP_ID:
      bible_dictionary_set_id (self, g_value_get_uint (value));
      break;
    case PROP_LOCALE:
      bible_dictionary_set_locale (self, g_value_get_string (value));
      break;
    case PROP_TERM:
      bible_dictionary_set_term (self, g_value_get_string (value));
      break;
    case PROP_DEFINITION:
      bible_dictionary_set_definition (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_dictionary_finalize (GObject *object)
{
  Dictionary *self = BIBLE_DICTIONARY (object);

  g_clear_pointer (&self->locale, g_free);
  g_clear_pointer (&self->term, g_free);
  g_clear_pointer (&self->definition, g_free);

  G_OBJECT_CLASS (bible_dictionary_parent_class)->finalize (object);
}

static void
bible_dictionary_class_init (DictionaryClass *klass)
{
  GObjectClass    *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *models_class = G_ORM_MODELS_CLASS (klass);

  object_class->get_property = bible_dictionary_get_property;
  object_class->set_property = bible_dictionary_set_property;
  object_class->finalize     = bible_dictionary_finalize;

  g_orm_models_class_set_table_name (models_class, "bibleDictionary");

  properties[PROP_ID] =
    g_param_spec_uint ("id",
                       "ID",
                       "Identificador único do termo no banco de dados",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_LOCALE] =
    g_param_spec_string ("locale",
                         "Locale",
                         "Código de idioma ou localidade do termo",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_TERM] =
    g_param_spec_string ("term",
                         "Term",
                         "Termo do dicionário bíblico",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  properties[PROP_DEFINITION] =
    g_param_spec_string ("definition",
                         "Definition",
                         "Definição do termo",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static void
bible_dictionary_init (Dictionary *self)
{
  self->id         = 0;
  self->locale     = NULL;
  self->term       = NULL;
  self->definition = NULL;
}

Dictionary *
bible_dictionary_new (void)
{
  return g_object_new (BIBLE_TYPE_DICTIONARY, NULL);
}
