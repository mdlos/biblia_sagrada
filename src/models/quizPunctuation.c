/* quizPunctuation.h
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

#include "quizPunctuation.h"

struct _Punctuation {
  GOrmModels parent_instance;

  guint id;
  gchar *user_code;   /* Quiz Punctuation User Code */
  gchar *medal_code;  /* Quiz Punctuation Medal Code */
  gint  value;
};

G_DEFINE_FINAL_TYPE (Punctuation, quiz_punctuation, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_USER_CODE,
  PROP_MEDAL_CODE,
  PROP_VALUE,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

/* Dispose e Finalize para gerenciamento de memória */
static void
quiz_punctuation_finalize (GObject *object)
{
  Punctuation *self = QUIZ_PUNCTUATION (object);

  g_free (self->user_code);
  g_free (self->medal_code);

  G_OBJECT_CLASS (quiz_punctuation_parent_class)->finalize (object);
}

/* Getter das Propriedades */
static void
quiz_punctuation_get_property (GObject    *object,
                               guint       property_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  Punctuation *self = QUIZ_PUNCTUATION (object);

  switch (property_id) {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_USER_CODE:
      g_value_set_string (value, self->user_code);
      break;
    case PROP_MEDAL_CODE:
      g_value_set_string (value, self->medal_code);
      break;
    case PROP_VALUE:
      g_value_set_int (value, self->value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}

/* Setter das Propriedades */
static void
quiz_punctuation_set_property (GObject      *object,
                               guint         property_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  Punctuation *self = QUIZ_PUNCTUATION (object);

  switch (property_id) {
    case PROP_ID:
      self->id = g_value_get_uint (value);
      break;
    case PROP_USER_CODE:
      quiz_punctuation_set_user_code (self, g_value_get_string (value));
      break;
    case PROP_MEDAL_CODE:
      quiz_punctuation_set_medal_code (self, g_value_get_string (value));
      break;
    case PROP_VALUE:
      quiz_punctuation_set_value (self, g_value_get_int (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}

/* Inicialização da Classe */
static void
quiz_punctuation_class_init (PunctuationClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *orm_class = G_ORM_MODELS_CLASS (klass);

  gobject_class->finalize = quiz_punctuation_finalize;
  gobject_class->get_property = quiz_punctuation_get_property;
  gobject_class->set_property = quiz_punctuation_set_property;

  /* Define o nome da tabela no ORM */
  g_orm_models_class_set_table_name (orm_class, "quizPunctuation");

  /* Registro das Propriedades */
  properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Unique identifier",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_USER_CODE] =
    g_param_spec_string ("user-code", "User Code", "Quiz Punctuation User Code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_MEDAL_CODE] =
    g_param_spec_string ("medal-code", "Medal Code", "Quiz Punctuation Medal Code",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_VALUE] =
    g_param_spec_int ("value", "Value", "Punctuation value",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPERTIES, properties);
}

/* Inicialização da Instância */
static void
quiz_punctuation_init (Punctuation *self)
{
  self->id = 0;
  self->user_code = NULL;
  self->medal_code = NULL;
  self->value = 0;
}

Punctuation *
quiz_punctuation_new (void)
{
  return g_object_new (QUIZ_TYPE_PUNCTUATION, NULL);
}

/* =========================================================================
 * GETTERS E SETTERS PÚBLICOS
 * ========================================================================= */

guint
quiz_punctuation_get_id (Punctuation *self)
{
  g_return_val_if_fail (QUIZ_IS_PUNCTUATION (self), 0);
  return self->id;
}

void
quiz_punctuation_set_id (Punctuation *self, guint id)
{
  g_return_if_fail (QUIZ_IS_PUNCTUATION (self));
  if (self->id != id) {
    self->id = id;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
  }
}

const gchar *
quiz_punctuation_get_user_code (Punctuation *self)
{
  g_return_val_if_fail (QUIZ_IS_PUNCTUATION (self), NULL);
  return self->user_code;
}

void
quiz_punctuation_set_user_code (Punctuation *self, const gchar *user_code)
{
  g_return_if_fail (QUIZ_IS_PUNCTUATION (self));
  if (g_strcmp0 (self->user_code, user_code) != 0) {
    g_free (self->user_code);
    self->user_code = g_strdup (user_code);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_USER_CODE]);
  }
}

const gchar *
quiz_punctuation_get_medal_code (Punctuation *self)
{
  g_return_val_if_fail (QUIZ_IS_PUNCTUATION (self), NULL);
  return self->medal_code;
}

void
quiz_punctuation_set_medal_code (Punctuation *self, const gchar *medal_code)
{
  g_return_if_fail (QUIZ_IS_PUNCTUATION (self));
  if (g_strcmp0 (self->medal_code, medal_code) != 0) {
    g_free (self->medal_code);
    self->medal_code = g_strdup (medal_code);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MEDAL_CODE]);
  }
}

gint
quiz_punctuation_get_value (Punctuation *self)
{
  g_return_val_if_fail (QUIZ_IS_PUNCTUATION (self), 0);
  return self->value;
}

void
quiz_punctuation_set_value (Punctuation *self, gint value)
{
  g_return_if_fail (QUIZ_IS_PUNCTUATION (self));
  if (self->value != value) {
    self->value = value;
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VALUE]);
  }
}

gint
quiz_punctuation_get_total (const gchar* author_uid, const gchar* medal_code, GOrmContext *context, GError **error)
{
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GPtrArray *res  = NULL;

  gint total = 0;

  GValue author_uid_value = G_VALUE_INIT;
  GValue medal_code_value = G_VALUE_INIT;

  g_value_init(&author_uid_value, G_TYPE_STRING);
  g_value_set_string(&author_uid_value, author_uid);
  query = g_orm_query_filter (query, "user_code","=", &author_uid_value, NULL);

  g_value_init(&medal_code_value, G_TYPE_STRING);
  g_value_set_string(&medal_code_value, medal_code);
  query = g_orm_query_filter (query, "medal_code","=", &medal_code_value, NULL);

  res = g_orm_models_filter (QUIZ_TYPE_PUNCTUATION, query, error, context);

  g_value_unset(&author_uid_value);
  g_value_unset(&medal_code_value);

  if (error && *error){
    return total;
  }

  if (res->len < 1){
    return total;
  }

  for (guint i=0;i < res->len;i++){
    Punctuation *pct = QUIZ_PUNCTUATION (g_ptr_array_index (res, i));
    total += quiz_punctuation_get_value (pct);
  }

  g_ptr_array_unref (res);

  return total;
}
