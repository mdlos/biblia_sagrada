/* quizMedal.c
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
#include <libgorm.h>

#include "quizMedal.h"

struct _Medal {
  GOrmModels parent_instance;

  guint id;
  gchar *name;   /* Quiz Medal Name */
  gchar *code;   /* Quiz Medal Code */
  gchar *icone;  /* Quiz Medal Icone */
  guint talents; /* Quiz Talents Objective Required */
  gchar *locale; /* Quiz Locale */
};

G_DEFINE_FINAL_TYPE (Medal, quiz_medal, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_NAME,
  PROP_CODE,
  PROP_ICONE,
  PROP_TALENTS,
  PROP_LOCALE,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

/* --- Ciclo de Vida: Liberação de Memória --- */
static void
quiz_medal_finalize (GObject *object)
{
  Medal *self = QUIZ_MEDAL (object);

  g_free (self->name);
  g_free (self->code);
  g_free (self->icone);
  g_free (self->locale);

  G_OBJECT_CLASS (quiz_medal_parent_class)->finalize (object);
}

/* --- Sistema de Propriedades: Getters --- */
static void
quiz_medal_get_property (GObject    *object,
                         guint       property_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  Medal *self = QUIZ_MEDAL (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_NAME:
      g_value_set_string (value, self->name);
      break;
    case PROP_CODE:
      g_value_set_string (value, self->code);
      break;
    case PROP_ICONE:
      g_value_set_string (value, self->icone);
      break;
    case PROP_TALENTS:
      g_value_set_uint (value, self->talents);
      break;
    case PROP_LOCALE:
      g_value_set_string (value, self->locale);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* --- Sistema de Propriedades: Setters --- */
static void
quiz_medal_set_property (GObject      *object,
                         guint         property_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  Medal *self = QUIZ_MEDAL (object);

  switch (property_id)
    {
    case PROP_ID:
      quiz_medal_set_id (self, g_value_get_uint (value));
      break;
    case PROP_NAME:
      quiz_medal_set_name (self, g_value_get_string (value));
      break;
    case PROP_CODE:
      quiz_medal_set_code (self, g_value_get_string (value));
      break;
    case PROP_ICONE:
      quiz_medal_set_icone (self, g_value_get_string (value));
      break;
    case PROP_TALENTS:
      quiz_medal_set_talents (self, g_value_get_uint (value));
      break;
    case PROP_LOCALE:
      quiz_medal_set_locale (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* --- Inicialização da Classe --- */
static void
quiz_medal_class_init (MedalClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *orm_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize = quiz_medal_finalize;
  object_class->get_property = quiz_medal_get_property;
  object_class->set_property = quiz_medal_set_property;

  g_orm_models_class_set_table_name (orm_class, "quizMedal");

  properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Quiz Medal ID",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_NAME] =
    g_param_spec_string ("name", "Name", "Quiz Medal Name",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CODE] =
    g_param_spec_string ("code", "Code", "Quiz Medal Code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_ICONE] =
    g_param_spec_string ("icone", "Icone", "Quiz Medal Icone",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_TALENTS] =
    g_param_spec_uint ("talents", "Talents", "Quiz Talents Objective Required",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Quiz Locale",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

/* --- Inicialização da Instância --- */
static void
quiz_medal_init (Medal *self)
{
  self->id = 0;
  self->name = NULL;
  self->code = NULL;
  self->icone = NULL;
  self->talents = 0;
  self->locale = NULL;
}

Medal *
quiz_medal_new (void)
{
  return g_object_new (QUIZ_TYPE_MEDAL, NULL);
}

Medal *
quiz_medal_new_with_data (gchar* locale, gchar* code, GOrmContext *context, GError **error)
{
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GPtrArray *res;

  GValue locale_value = G_VALUE_INIT;
  GValue code_value = G_VALUE_INIT;

  g_orm_query_set_limit (query, 1);

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string(&locale_value, locale);
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  g_value_init(&code_value, G_TYPE_STRING);
  g_value_set_string(&code_value, code);
  query = g_orm_query_filter (query, "code","=", &code_value, NULL);

  res = g_orm_models_filter (QUIZ_TYPE_MEDAL, query, error, context);

  g_value_unset(&locale_value);
  g_value_unset(&code_value);

  if (error && *error){
    return NULL;
  }

  if (res->len < 1){
    return NULL;
  }

  return QUIZ_MEDAL (g_ptr_array_index (res, 0));
}

/* --- Métodos Públicos: Getters e Setters --- */

guint
quiz_medal_get_id (Medal *self)
{
  g_return_val_if_fail (QUIZ_IS_MEDAL (self), 0);
  return self->id;
}

void
quiz_medal_set_id (Medal *self, guint id)
{
  g_return_if_fail (QUIZ_IS_MEDAL (self));
  if (self->id != id)
    {
      self->id = id;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
    }
}

const gchar *
quiz_medal_get_name (Medal *self)
{
  g_return_val_if_fail (QUIZ_IS_MEDAL (self), NULL);
  return self->name;
}

void
quiz_medal_set_name (Medal *self, const gchar *name)
{
  g_return_if_fail (QUIZ_IS_MEDAL (self));
  if (g_strcmp0 (self->name, name) != 0)
    {
      g_free (self->name);
      self->name = g_strdup (name);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_NAME]);
    }
}

const gchar *
quiz_medal_get_code (Medal *self)
{
  g_return_val_if_fail (QUIZ_IS_MEDAL (self), NULL);
  return self->code;
}

void
quiz_medal_set_code (Medal *self, const gchar *code)
{
  g_return_if_fail (QUIZ_IS_MEDAL (self));
  if (g_strcmp0 (self->code, code) != 0)
    {
      g_free (self->code);
      self->code = g_strdup (code);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CODE]);
    }
}

const gchar *
quiz_medal_get_icone (Medal *self)
{
  g_return_val_if_fail (QUIZ_IS_MEDAL (self), NULL);
  return self->icone;
}

void
quiz_medal_set_icone (Medal *self, const gchar *icone)
{
  g_return_if_fail (QUIZ_IS_MEDAL (self));
  if (g_strcmp0 (self->icone, icone) != 0)
    {
      g_free (self->icone);
      self->icone = g_strdup (icone);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ICONE]);
    }
}

guint
quiz_medal_get_talents (Medal *self)
{
  g_return_val_if_fail (QUIZ_IS_MEDAL (self), 0);
  return self->talents;
}

void
quiz_medal_set_talents (Medal *self, guint talents)
{
  g_return_if_fail (QUIZ_IS_MEDAL (self));
  if (self->talents != talents)
    {
      self->talents = talents;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TALENTS]);
    }
}

const gchar *
quiz_medal_get_locale (Medal *self)
{
  g_return_val_if_fail (QUIZ_IS_MEDAL (self), NULL);
  return self->locale;
}

void
quiz_medal_set_locale (Medal *self, const gchar *locale)
{
  g_return_if_fail (QUIZ_IS_MEDAL (self));
  if (g_strcmp0 (self->locale, locale) != 0)
    {
      g_free (self->locale);
      self->locale = g_strdup (locale);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOCALE]);
    }
}
