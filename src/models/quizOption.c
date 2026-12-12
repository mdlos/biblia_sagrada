/* quizOption.c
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

#include "quizOption.h"

struct _Option {
  GOrmModels parent_instance;

  guint id;
  gchar *text;      /* Quiz Text */
  gboolean correct; /* Quiz Correct Option */
  guint quiz_id;    /* Quiz ID */
};

G_DEFINE_FINAL_TYPE (Option, quiz_option, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_TEXT,
  PROP_CORRECT,
  PROP_QUIZ_ID,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

/* --- Ciclo de Vida: Liberação de Memória --- */
static void
quiz_option_finalize (GObject *object)
{
  Option *self = QUIZ_OPTION (object);

  g_free (self->text);

  G_OBJECT_CLASS (quiz_option_parent_class)->finalize (object);
}

/* --- Sistema de Propriedades: Getters --- */
static void
quiz_option_get_property (GObject    *object,
                          guint       property_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  Option *self = QUIZ_OPTION (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_TEXT:
      g_value_set_string (value, self->text);
      break;
    case PROP_CORRECT:
      g_value_set_boolean (value, self->correct);
      break;
    case PROP_QUIZ_ID:
      g_value_set_uint (value, self->quiz_id);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* --- Sistema de Propriedades: Setters --- */
static void
quiz_option_set_property (GObject      *object,
                          guint         property_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  Option *self = QUIZ_OPTION (object);

  switch (property_id)
    {
    case PROP_ID:
      quiz_option_set_id (self, g_value_get_uint (value));
      break;
    case PROP_TEXT:
      quiz_option_set_text (self, g_value_get_string (value));
      break;
    case PROP_CORRECT:
      quiz_option_set_correct (self, g_value_get_boolean (value));
      break;
    case PROP_QUIZ_ID:
      quiz_option_set_quiz_id (self, g_value_get_uint (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* --- Inicialização da Classe --- */
static void
quiz_option_class_init (OptionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *orm_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize = quiz_option_finalize;
  object_class->get_property = quiz_option_get_property;
  object_class->set_property = quiz_option_set_property;

  g_orm_models_class_set_table_name (orm_class, "quizOptions");

  properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Quiz Option ID",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_TEXT] =
    g_param_spec_string ("text", "Text", "Quiz Option Text",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CORRECT] =
    g_param_spec_boolean ("correct", "Correct", "Is this the correct option?",
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_QUIZ_ID] =
    g_param_spec_uint ("quiz-id", "Quiz ID", "Foreign Key reference to Quiz ID",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

/* --- Inicialização da Instância --- */
static void
quiz_option_init (Option *self)
{
  self->id = 0;
  self->text = NULL;
  self->correct = FALSE;
  self->quiz_id = 0;
}

/* --- Construtor --- */
Option *
quiz_option_new (void)
{
  return g_object_new (QUIZ_TYPE_OPTION, NULL);
}

/* --- Métodos Públicos: Getters e Setters --- */

guint
quiz_option_get_id (Option *self)
{
  g_return_val_if_fail (QUIZ_IS_OPTION (self), 0);
  return self->id;
}

void
quiz_option_set_id (Option *self, guint id)
{
  g_return_if_fail (QUIZ_IS_OPTION (self));
  if (self->id != id)
    {
      self->id = id;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
    }
}

const gchar *
quiz_option_get_text (Option *self)
{
  g_return_val_if_fail (QUIZ_IS_OPTION (self), NULL);
  return self->text;
}

void
quiz_option_set_text (Option *self, const gchar *text)
{
  g_return_if_fail (QUIZ_IS_OPTION (self));
  if (g_strcmp0 (self->text, text) != 0)
    {
      g_free (self->text);
      self->text = g_strdup (text);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TEXT]);
    }
}

gboolean
quiz_option_get_correct (Option *self)
{
  g_return_val_if_fail (QUIZ_IS_OPTION (self), FALSE);
  return self->correct;
}

void
quiz_option_set_correct (Option *self, gboolean correct)
{
  g_return_if_fail (QUIZ_IS_OPTION (self));
  if (self->correct != correct)
    {
      self->correct = correct;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CORRECT]);
    }
}

guint
quiz_option_get_quiz_id (Option *self)
{
  g_return_val_if_fail (QUIZ_IS_OPTION (self), 0);
  return self->quiz_id;
}

void
quiz_option_set_quiz_id (Option *self, guint quiz_id)
{
  g_return_if_fail (QUIZ_IS_OPTION (self));
  if (self->quiz_id != quiz_id)
    {
      self->quiz_id = quiz_id;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_QUIZ_ID]);
    }
}
