/* quizOption.h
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

#ifndef QUIZ_OPTION_H
#define QUIZ_OPTION_H

#include <glib-object.h>
#include <libgorm.h>

G_BEGIN_DECLS

#define QUIZ_TYPE_OPTION (quiz_option_get_type ())

G_DECLARE_FINAL_TYPE (Option, quiz_option, QUIZ, OPTION, GOrmModels)

/* --- Construtor --- */
Option      *quiz_option_new            (void);

/* --- Métodos Públicos: Getters e Setters --- */

guint        quiz_option_get_id         (Option      *self);
void         quiz_option_set_id         (Option      *self,
                                         guint        id);

const gchar *quiz_option_get_text       (Option      *self);
void         quiz_option_set_text       (Option      *self,
                                         const gchar *text);

gboolean     quiz_option_get_correct    (Option      *self);
void         quiz_option_set_correct    (Option      *self,
                                         gboolean     correct);

guint        quiz_option_get_quiz_id    (Option      *self);
void         quiz_option_set_quiz_id    (Option      *self,
                                         guint        quiz_id);

G_END_DECLS

#endif /* QUIZ_OPTION_H */
