/* quizQuestion.h
 *
 * Copyright 2026 Teofanes Paz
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

#ifndef QUIZ_QUESTION_H
#define QUIZ_QUESTION_H

#include <glib-object.h>
#include <libgorm.h>

#include "quizOption.h"

G_BEGIN_DECLS

#define QUIZ_TYPE_QUESTION (quiz_question_get_type ())

G_DECLARE_FINAL_TYPE (Question, quiz_question, QUIZ, QUESTION, GOrmModels)

/* --- Construtor --- */
Question    *quiz_question_new            (void);
Question    *bible_question_new_ramdom    (const gchar* locale,
                                           GOrmContext *context, GError **error);

/* --- Métodos Públicos: Getters e Setters --- */

guint        quiz_question_get_id         (Question    *self);
void         quiz_question_set_id         (Question    *self,
                                           guint        id);

const gchar *quiz_question_get_quiz       (Question    *self);
void         quiz_question_set_quiz       (Question    *self,
                                           const gchar *quiz);

gint         quiz_question_get_talents    (Question    *self);
void         quiz_question_set_talents    (Question    *self,
                                           gint         talents);

const gchar *quiz_question_get_tip        (Question    *self);
void         quiz_question_set_tip        (Question    *self,
                                           const gchar *tip);

guint        quiz_question_get_bNumber_ref (Question  *self);
void         quiz_question_set_bNumber_ref (Question  *self,
                                           guint        b_number_ref);

guint        quiz_question_get_cNumber_ref (Question  *self);
void         quiz_question_set_cNumber_ref (Question  *self,
                                           guint        c_number_ref);

guint        quiz_question_get_vNumber_ref (Question  *self);
void         quiz_question_set_vNumber_ref (Question  *self,
                                           guint        v_number_ref);

const gchar *quiz_question_get_locale      (Question    *self);
void         quiz_question_set_locale      (Question    *self,
                                           const gchar *locale);

const gchar *quiz_question_get_medal_code  (Question    *self);
void         quiz_question_set_medal_code  (Question    *self,
                                           const gchar *medal_code);

GListStore *quiz_question_get_options (Question *self, GOrmContext* ctx, GError **error);

G_END_DECLS

#endif /* QUIZ_QUESTION_H */
