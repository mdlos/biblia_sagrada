/* quizQuestion.c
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

#include "quizQuestion.h"

struct _Question {
  GOrmModels parent_instance;

  guint id;
  gchar *quiz;       /* Quiz Text */
  gint  talents;     /* Quiz Reward Talents  */
  gchar *tip;        /* Quiz Tip */
  guint bNumberRef;  /* Quiz Book Number */
  guint cNumberRef;  /* Quiz Chapter Number */
  guint vNumberRef;  /* Quiz Verse Number */
  gchar *locale;     /* Quiz Locale */
  gchar *medal_code; /* Quiz Objective Medal */
};


G_DEFINE_FINAL_TYPE (Question, quiz_question, G_ORM_TYPE_MODELS)

enum {
  PROP_0,
  PROP_ID,
  PROP_QUIZ,
  PROP_TALENTS,
  PROP_TIP,
  PROP_BNUMBER_REF,
  PROP_CNUMBER_REF,
  PROP_VNUMBER_REF,
  PROP_LOCALE,
  PROP_MEDAL_CODE,
  N_PROPERTIES
};

static GParamSpec *properties[N_PROPERTIES] = { NULL, };

/* --- Ciclo de Vida: Liberação de Memória --- */
static void
quiz_question_finalize (GObject *object)
{
  Question *self = QUIZ_QUESTION (object);

  g_free (self->quiz);
  g_free (self->tip);
  g_free (self->locale);
  g_free (self->medal_code);

  G_OBJECT_CLASS (quiz_question_parent_class)->finalize (object);
}

/* --- Sistema de Propriedades: Getters --- */
static void
quiz_question_get_property (GObject    *object,
                            guint       property_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  Question *self = QUIZ_QUESTION (object);

  switch (property_id)
    {
    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;
    case PROP_QUIZ:
      g_value_set_string (value, self->quiz);
      break;
    case PROP_TALENTS:
      g_value_set_int (value, self->talents);
      break;
    case PROP_TIP:
      g_value_set_string (value, self->tip);
      break;
    case PROP_BNUMBER_REF:
      g_value_set_uint (value, self->bNumberRef);
      break;
    case PROP_CNUMBER_REF:
      g_value_set_uint (value, self->cNumberRef);
      break;
    case PROP_VNUMBER_REF:
      g_value_set_uint (value, self->vNumberRef);
      break;
    case PROP_LOCALE:
      g_value_set_string (value, self->locale);
      break;
    case PROP_MEDAL_CODE:
      g_value_set_string (value, self->medal_code);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* --- Sistema de Propriedades: Setters --- */
static void
quiz_question_set_property (GObject      *object,
                            guint         property_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  Question *self = QUIZ_QUESTION (object);

  switch (property_id)
    {
    case PROP_ID:
      quiz_question_set_id (self, g_value_get_uint (value));
      break;
    case PROP_QUIZ:
      quiz_question_set_quiz (self, g_value_get_string (value));
      break;
    case PROP_TALENTS:
      quiz_question_set_talents (self, g_value_get_int (value));
      break;
    case PROP_TIP:
      quiz_question_set_tip (self, g_value_get_string (value));
      break;
    case PROP_BNUMBER_REF:
      quiz_question_set_bNumber_ref (self, g_value_get_uint (value));
      break;
    case PROP_CNUMBER_REF:
      quiz_question_set_cNumber_ref (self, g_value_get_uint (value));
      break;
    case PROP_VNUMBER_REF:
      quiz_question_set_vNumber_ref (self, g_value_get_uint (value));
      break;
    case PROP_LOCALE:
      quiz_question_set_locale (self, g_value_get_string (value));
      break;
    case PROP_MEDAL_CODE:
      quiz_question_set_medal_code (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

/* --- Inicialização da Classe --- */
static void
quiz_question_class_init (QuestionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GOrmModelsClass *orm_class = G_ORM_MODELS_CLASS (klass);

  object_class->finalize = quiz_question_finalize;
  object_class->get_property = quiz_question_get_property;
  object_class->set_property = quiz_question_set_property;

  g_orm_models_class_set_table_name (orm_class, "quiz");

  properties[PROP_ID] =
    g_param_spec_uint ("id", "ID", "Quiz Question ID",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_QUIZ] =
    g_param_spec_string ("quiz", "Quiz", "Quiz Text",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_TALENTS] =
    g_param_spec_int ("talents", "Talents", "Quiz Reward Talents",
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_TIP] =
    g_param_spec_string ("tip", "Tip", "Quiz Tip",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_BNUMBER_REF] =
    g_param_spec_uint ("bNumberRef", "bNumberRef", "Quiz Book Number",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_CNUMBER_REF] =
    g_param_spec_uint ("cNumberRef", "cNumberRef", "Quiz Chapter Number",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_VNUMBER_REF] =
    g_param_spec_uint ("vNumberRef", "vNumberRef", "Quiz Verse Number",
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_LOCALE] =
    g_param_spec_string ("locale", "Locale", "Quiz Locale",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  properties[PROP_MEDAL_CODE] =
    g_param_spec_string ("medal-code", "Medal Code", "Quiz Objective Medal",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPERTIES, properties);
}

/* --- Inicialização da Instância --- */
static void
quiz_question_init (Question *self)
{
  self->id = 0;
  self->quiz = NULL;
  self->talents = 0;
  self->tip = NULL;
  self->bNumberRef = 0;
  self->cNumberRef = 0;
  self->vNumberRef = 0;
  self->locale = NULL;
  self->medal_code = NULL;
}

/* --- Construtor --- */
Question *
quiz_question_new (void)
{
  return g_object_new (QUIZ_TYPE_QUESTION, NULL);
}

Question *
bible_question_new_ramdom (const gchar* locale, GOrmContext *context, GError **error){
  g_autoptr(GOrmQuery) query = g_orm_query_new ();
  GPtrArray *quiz;
  GValue locale_value = G_VALUE_INIT;

  g_orm_query_set_limit (query, 1);
  g_orm_query_set_order_by (query, "RANDOM()");

  g_value_init(&locale_value, G_TYPE_STRING);
  g_value_set_string(&locale_value, locale);
  query = g_orm_query_filter (query, "locale","=", &locale_value, NULL);

  quiz = g_orm_models_filter (QUIZ_TYPE_QUESTION, query, error, context);

  g_value_unset(&locale_value);
  if (quiz->len < 1){
    return NULL;
  }

  return QUIZ_QUESTION (g_ptr_array_index (quiz, 0));
}

/* --- Métodos Públicos: Getters e Setters --- */

guint
quiz_question_get_id (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), 0);
  return self->id;
}

void
quiz_question_set_id (Question *self, guint id)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (self->id != id)
    {
      self->id = id;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
    }
}

const gchar *
quiz_question_get_quiz (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), NULL);
  return self->quiz;
}

void
quiz_question_set_quiz (Question *self, const gchar *quiz)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (g_strcmp0 (self->quiz, quiz) != 0)
    {
      g_free (self->quiz);
      self->quiz = g_strdup (quiz);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_QUIZ]);
    }
}

gint
quiz_question_get_talents (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), 0);
  return self->talents;
}

void
quiz_question_set_talents (Question *self, gint talents)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (self->talents != talents)
    {
      self->talents = talents;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TALENTS]);
    }
}

const gchar *
quiz_question_get_tip (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), NULL);
  return self->tip;
}

void
quiz_question_set_tip (Question *self, const gchar *tip)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (g_strcmp0 (self->tip, tip) != 0)
    {
      g_free (self->tip);
      self->tip = g_strdup (tip);
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TIP]);
    }
}

guint
quiz_question_get_bNumber_ref (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), 0);
  return self->bNumberRef;
}

void
quiz_question_set_bNumber_ref (Question *self, guint b_number_ref)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (self->bNumberRef != b_number_ref)
    {
      self->bNumberRef = b_number_ref;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_BNUMBER_REF]);
    }
}

guint
quiz_question_get_cNumber_ref (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), 0);
  return self->cNumberRef;
}

void
quiz_question_set_cNumber_ref (Question *self, guint c_number_ref)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (self->cNumberRef != c_number_ref)
    {
      self->cNumberRef = c_number_ref;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CNUMBER_REF]);
    }
}

guint
quiz_question_get_vNumber_ref (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), 0);
  return self->vNumberRef;
}

void
quiz_question_set_vNumber_ref (Question *self, guint v_number_ref)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (self->vNumberRef != v_number_ref)
    {
      self->vNumberRef = v_number_ref;
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VNUMBER_REF]);
    }
}

const gchar *
quiz_question_get_locale (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), NULL);
  return self->locale;

}

void
quiz_question_set_locale (Question *self, const gchar *locale)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (g_strcmp0 (self->locale, locale) != 0){
    g_free (self->locale);
    self->locale = g_strdup (locale);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOCALE]);
  }
}

const gchar *
quiz_question_get_medal_code (Question *self)
{
  g_return_val_if_fail (QUIZ_IS_QUESTION (self), NULL);
  return self->medal_code;
}

void
quiz_question_set_medal_code (Question *self, const gchar *medal_code)
{
  g_return_if_fail (QUIZ_IS_QUESTION (self));
  if (g_strcmp0 (self->medal_code, medal_code) != 0){
    g_free (self->medal_code);
    self->medal_code = g_strdup (medal_code);
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MEDAL_CODE]);
  }
}

GListStore *
quiz_question_get_options (Question *self, GOrmContext* ctx, GError **error){
  g_autoptr (GOrmQuery) query = g_orm_query_new ();
  GListStore *store;

  GValue qid_value = G_VALUE_INIT;

  g_value_init(&qid_value, G_TYPE_INT);
  g_value_set_int(&qid_value, self->id);
  query = g_orm_query_filter (query, "quiz_id","=", &qid_value, NULL);

  g_orm_query_set_order_by (query, "RANDOM()");

  store = g_orm_models_filter_get_store (QUIZ_TYPE_OPTION, query, ctx, error);

  g_value_unset(&qid_value);

  return store;
}
